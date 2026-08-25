/**
 * @file        rfid.c
 * @brief       RFID 读卡器驱动 - USART3, 9600 8N1, 环形缓冲 + 帧解析
 *              帧格式: 04 0C 02 30 00 X4 X3 X2 X1 YY ZZ (12 字节)
 *              校验: XOR[0..10] 再取反 == ZZ
 */

#include "rfid.h"
#include <string.h>

/* ======================== USART3 句柄 ======================== */
static UART_HandleTypeDef huart3;

/* ======================== 环形缓冲区 ======================== */
#define RFID_BUF_SIZE  128
static uint8_t  rx_buf[RFID_BUF_SIZE];
static uint16_t rx_head = 0;
static uint16_t rx_tail = 0;

/* ======================== 解析结果 ======================== */
static volatile uint32_t rfid_card_id = 0;

/* ======================== USART3 硬件初始化 ======================== */
static void MX_USART3_UART_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_USART3_CLK_ENABLE();

    /* PB11 = USART3_RX, AF7 */
    GPIO_InitTypeDef gpio;
    gpio.Pin       = GPIO_PIN_11;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF7_USART3;
    HAL_GPIO_Init(GPIOB, &gpio);

    huart3.Instance          = USART3;
    huart3.Init.BaudRate     = 9600;
    huart3.Init.WordLength   = UART_WORDLENGTH_8B;
    huart3.Init.StopBits     = UART_STOPBITS_1;
    huart3.Init.Parity       = UART_PARITY_NONE;
    huart3.Init.Mode         = UART_MODE_RX;
    huart3.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart3.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart3);

    HAL_NVIC_SetPriority(USART3_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(USART3_IRQn);
}

/* ======================== 初始化 ======================== */
void rfid_init(UART_HandleTypeDef *huart)
{
    (void)huart;
    rx_head = 0;
    rx_tail = 0;
    rfid_card_id = 0;
    MX_USART3_UART_Init();
    __HAL_UART_ENABLE_IT(&huart3, UART_IT_RXNE);    /* 使能接收中断 */
}

/* ======================== USART3 中断处理 ======================== */
void USART3_IRQHandler(void)
{
    uint32_t sr = USART3->ISR;

    if (sr & USART_ISR_RXNE_RXFNE) {
        uint8_t byte = (uint8_t)(USART3->RDR & 0xFF);
        rfid_uart_irq_handler(byte);
    }

    if (sr & USART_ISR_ORE) {
        (void)USART3->RDR;      /* 读 RDR 清除溢出标志 */
    }
}

/* ======================== 中断逐字节喂入环形缓冲 ======================== */
void rfid_uart_irq_handler(uint8_t byte)
{
    rx_buf[rx_head] = byte;
    rx_head = (rx_head + 1) % RFID_BUF_SIZE;
    if (rx_head == rx_tail) {
        rx_tail = (rx_tail + 1) % RFID_BUF_SIZE;    /* 缓冲区满，丢弃最旧字节 */
    }
}

/* ======================== 帧解析 ======================== */

/**
 * @brief       从环形缓冲区中提取并校验 RFID 数据帧
 * @note        帧头: 04 0C 02 30, 第 4 字节为状态码(0x00=成功)
 *              卡号为 big-endian 4 字节(frames[5..8])
 *              校验: XOR[0..10] 取反 == frame[11]
 */
static void rfid_parse(void)
{
    while (1) {
        uint16_t len = (rx_head + RFID_BUF_SIZE - rx_tail) % RFID_BUF_SIZE;
        if (len < 12) return;

        /* 搜索帧头 04 0C 02 30 */
        int found = -1;
        for (uint16_t i = 0; i <= len - 12; i++) {
            uint16_t idx = (rx_tail + i) % RFID_BUF_SIZE;
            if (rx_buf[idx] == 0x04 &&
                rx_buf[(idx + 1) % RFID_BUF_SIZE] == 0x0C &&
                rx_buf[(idx + 2) % RFID_BUF_SIZE] == 0x02 &&
                rx_buf[(idx + 3) % RFID_BUF_SIZE] == 0x30) {
                found = i;
                break;
            }
        }

        if (found < 0) {
            rx_tail = (rx_head + RFID_BUF_SIZE - 11) % RFID_BUF_SIZE;
            return;
        }

        rx_tail = (rx_tail + found) % RFID_BUF_SIZE;

        /* 提取 12 字节完整帧 */
        uint8_t frame[12];
        for (int i = 0; i < 12; i++) {
            frame[i] = rx_buf[(rx_tail + i) % RFID_BUF_SIZE];
        }
        rx_tail = (rx_tail + 12) % RFID_BUF_SIZE;

        if (frame[4] != 0x00) continue;     /* 状态码非成功，丢弃 */

        /* XOR 校验 */
        uint8_t xor_val = 0;
        for (int i = 0; i < 11; i++) xor_val ^= frame[i];
        if ((uint8_t)(~xor_val) != frame[11]) continue;

        /* 提取 4 字节卡号 (big-endian) */
        uint32_t id = ((uint32_t)frame[5] << 24) |
                      ((uint32_t)frame[6] << 16) |
                      ((uint32_t)frame[7] << 8)  |
                       (uint32_t)frame[8];
        rfid_card_id = id;
    }
}

/* ======================== 获取卡号 ======================== */
uint32_t rfid_get_card_id(void)
{
    rfid_parse();
    uint32_t id = rfid_card_id;
    rfid_card_id = 0;       /* 读后清空，防止重复触发 */
    return id;
}
