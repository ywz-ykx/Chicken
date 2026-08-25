/**
 * @file        sht30.c
 * @brief       SHT30 温湿度传感器驱动 - USART6, 9600 8N1, 环形缓冲解析
 *              数据格式: R:070.0RH 032.4C\r\n
 */

#include "sht30.h"
#include <string.h>
#include <stdio.h>

/* ======================== USART6 句柄 ======================== */
static UART_HandleTypeDef huart6;

/* ======================== 环形缓冲区 ======================== */
#define SHT30_BUF_SIZE  64
static uint8_t  rx_buf[SHT30_BUF_SIZE];
static uint16_t rx_head = 0;
static uint16_t rx_tail = 0;

/* ======================== 解析结果 ======================== */
static volatile float sht30_temp = 0.0f;
static volatile float sht30_humi = 0.0f;

/* ======================== USART6 硬件初始化 ======================== */
static void MX_USART6_UART_Init(void)
{
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_USART6_CLK_ENABLE();

    /* PG9  = USART6_RX, AF7 */
    GPIO_InitTypeDef gpio;
    gpio.Pin       = GPIO_PIN_9;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF7_USART6;
    HAL_GPIO_Init(GPIOG, &gpio);

    /* PG11 = USART6_TX, AF6 */
    gpio.Pin       = GPIO_PIN_11;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = 6;  /* AF6 = USART6_TX */
    HAL_GPIO_Init(GPIOG, &gpio);

    huart6.Instance          = USART6;
    huart6.Init.BaudRate     = 9600;
    huart6.Init.WordLength   = UART_WORDLENGTH_8B;
    huart6.Init.StopBits     = UART_STOPBITS_1;
    huart6.Init.Parity       = UART_PARITY_NONE;
    huart6.Init.Mode         = UART_MODE_TX_RX;
    huart6.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart6.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart6);

    /* 中断优先级设为 6 */
    HAL_NVIC_SetPriority(USART6_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(USART6_IRQn);
}

/* ======================== 初始化 ======================== */
void sht30_init(UART_HandleTypeDef *huart)
{
    (void)huart;
    rx_head = 0;
    rx_tail = 0;
    sht30_temp = 0.0f;
    sht30_humi = 0.0f;
    MX_USART6_UART_Init();
    __HAL_UART_ENABLE_IT(&huart6, UART_IT_RXNE);    /* 使能接收中断 */
}

/* ======================== USART6 中断处理 ======================== */
void USART6_IRQHandler(void)
{
    uint32_t sr = USART6->ISR;

    /* RXNE: 接收数据寄存器非空 */
    if (sr & USART_ISR_RXNE_RXFNE) {
        uint8_t byte = (uint8_t)(USART6->RDR & 0xFF);
        sht30_uart_irq_handler(byte);
    }

    /* ORE: 溢出错误，读 RDR 清除 */
    if (sr & USART_ISR_ORE) {
        (void)USART6->RDR;
    }
}

/* ======================== 中断逐字节喂入环形缓冲 ======================== */
void sht30_uart_irq_handler(uint8_t byte)
{
    rx_buf[rx_head] = byte;
    rx_head = (rx_head + 1) % SHT30_BUF_SIZE;
    if (rx_head == rx_tail) {
        rx_tail = (rx_tail + 1) % SHT30_BUF_SIZE;   /* 缓冲区满，丢弃最旧字节 */
    }
}

/* ======================== 解析一行数据 ======================== */
void sht30_parse(void)
{
    char line[SHT30_BUF_SIZE];
    uint16_t len = (rx_head + SHT30_BUF_SIZE - rx_tail) % SHT30_BUF_SIZE;
    if (len < 2) return;

    uint16_t r = rx_tail;
    uint16_t l = 0;
    int found = 0;

    for (uint16_t i = 0; i < len; i++) {
        char c = (char)rx_buf[r];
        r = (r + 1) % SHT30_BUF_SIZE;
        line[l++] = c;
        if (c == '\n' || l >= SHT30_BUF_SIZE - 1) {
            found = 1;
            break;
        }
    }

    if (!found) return;

    rx_tail = r;
    line[l] = '\0';

    /* 格式: "R:070.0RH 032.4C\r\n" */
    if (line[0] != 'R' || line[1] != ':') return;

    float h = 0.0f;
    float t = 0.0f;

    if (sscanf(line + 2, "%fRH %fC", &h, &t) == 2) {
        sht30_humi = h;
        sht30_temp = t;
    }
}

/* ======================== 获取温湿度数据 ======================== */
float sht30_get_temp(void)
{
    return sht30_temp;
}

float sht30_get_humi(void)
{
    return sht30_humi;
}
