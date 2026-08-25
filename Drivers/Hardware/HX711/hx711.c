/**
 * @file        hx711.c
 * @brief       HX711 称重传感器驱动 (10Hz/80Hz)
 *              PC3=DT(上拉), PC2=SCK(推挽)
 *
 *              RATE=GND → 10Hz(100ms), RATE=VCC → 80Hz(12.5ms)
 *              初始化自动检测速率，适配两种模式
 */

#include "hx711.h"
#include "FreeRTOS.h"
#include "task.h"

static int32_t g_tare    = 0;            /* 皮重偏移值 */
static float   g_scale   = 207.0f;       /* 比例系数 */
static int     g_rate_ms = 100;          /* 采样周期(ms), 默认 10Hz */

/* ======================== SCK 脉冲 ======================== */
static void pulse_sck(void)
{
    volatile int i;
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);
    for (i = 0; i < 100; i++) __NOP();
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
    for (i = 0; i < 100; i++) __NOP();
}

/* ======================== 初始化 ======================== */
void HX711_Init(void)
{
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef s = {0};
    s.Pin       = GPIO_PIN_2;
    s.Mode      = GPIO_MODE_OUTPUT_PP;
    s.Pull      = GPIO_NOPULL;
    s.Speed     = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &s);

    s.Pin       = GPIO_PIN_3;
    s.Mode      = GPIO_MODE_INPUT;
    s.Pull      = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC, &s);

    /* 上电复位，丢弃前几次读数 */
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);

    /* 等待芯片稳定 */
    HAL_Delay(200);

    /* 测两次读数间隔，自动判断 10Hz 还是 80Hz 模式 */
    uint32_t t0, t1;
    t0 = HAL_GetTick();
    while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_3)) {
        if (HAL_GetTick() - t0 > 300) {
            /* 超时: DT 一直为高，传感器未连接，设默认值后返回 */
            g_rate_ms = 100;
            return;
        }
    }
    for (int j = 0; j < 25; j++) pulse_sck();
    t0 = HAL_GetTick();

    while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_3)) {
        if (HAL_GetTick() - t0 > 300) break;
    }
    for (int j = 0; j < 25; j++) pulse_sck();
    t1 = HAL_GetTick();

    uint32_t dt = t1 - t0;
    if (dt < 30)  g_rate_ms = 15;   /* 读数间隔 < 30ms → 80Hz 模式 */
    else          g_rate_ms = 100;  /* 读数间隔 >= 30ms → 10Hz 模式 */

    /* 丢弃启动期间的不稳定数据 */
    for (int n = 0; n < 3; n++) {
        uint32_t tw = HAL_GetTick();
        while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_3)) {
            if (HAL_GetTick() - tw > 200) break;
        }
        if (HAL_GetTick() - tw <= 200) {
            for (int j = 0; j < 25; j++) pulse_sck();
        }
        HAL_Delay(g_rate_ms);
    }
}

/* ======================== 单次原始读取 ======================== */
int32_t HX711_Read(void)
{
    uint32_t t0 = HAL_GetTick();

    /* 等待 DT 拉低，让出 CPU */
    while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_3)) {
        if (HAL_GetTick() - t0 > 200) return 0;
        taskYIELD();
    }

    uint32_t data = 0;
    for (int i = 0; i < 24; i++) {
        pulse_sck();
        data <<= 1;
        if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_3)) data |= 1;
    }
    pulse_sck();  /* 第 25 个脉冲: 选择 A 通道 + 128 增益 */

    /* 24 位有符号数符号扩展 */
    if (data & 0x800000) data |= 0xFF000000;
    return (int32_t)data;
}

/* ======================== 去皮 (times 次求均值) ======================== */
void HX711_Tare(uint8_t times)
{
    int64_t sum = 0;
    int     cnt = 0;

    for (uint8_t i = 0; i < times; i++) {
        uint32_t t0 = HAL_GetTick();
        while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_3)) {
            if (HAL_GetTick() - t0 > 200) goto done;
            taskYIELD();
        }
        /* DT 已拉低 → 有数据可读 */
        uint32_t data = 0;
        for (int j = 0; j < 24; j++) {
            pulse_sck();
            data <<= 1;
            if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_3)) data |= 1;
        }
        pulse_sck();
        if (data & 0x800000) data |= 0xFF000000;
        sum += (int32_t)data;
        cnt++;
        vTaskDelay(pdMS_TO_TICKS(g_rate_ms));
    }
done:
    if (cnt > 0) g_tare = (int32_t)(sum / cnt);
}

/* ======================== 获取重量(g) ======================== */
int32_t HX711_GetWeight(void)
{
    int32_t raw = HX711_Read();
    if (raw == 0) return -1;            /* DT 超时，返回 -1 表示无效 */

    int32_t w = (int32_t)((raw - g_tare) / g_scale);
    return (w < 0) ? 0 : w;
}

int32_t HX711_GetTareOffset(void)      { return g_tare; }
void    HX711_SetTareOffset(int32_t o) { g_tare = o; }
void    HX711_SetScale(float s)        { if (s > 0.01f) g_scale = s; }
float   HX711_GetScale(void)           { return g_scale; }
