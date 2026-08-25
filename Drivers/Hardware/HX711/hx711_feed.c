/**
 * @file        hx711_feed.c
 * @brief       HX711 饲料称重传感器驱动 (第二路)
 *              PC4=SCK(推挽), PC5=DT(上拉输入), 10Hz/80Hz 自适应
 */
#include "hx711_feed.h"
#include "FreeRTOS.h"
#include "task.h"

static int32_t g_tare    = 0;            /* 皮重偏移值 */
static float   g_scale   = 207.0f;       /* 比例系数 */
static int     g_rate_ms = 100;          /* 采样周期(ms), 默认 10Hz */

/* SCK 脉冲 */
static void pulse_sck(void)
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, GPIO_PIN_SET);
    for (volatile int i = 0; i < 100; i++) __NOP();
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, GPIO_PIN_RESET);
    for (volatile int i = 0; i < 100; i++) __NOP();
}

/* 初始化 (含自动速率检测) */
void HX711_Feed_Init(void)
{
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef s = {0};
    s.Pin       = GPIO_PIN_4;
    s.Mode      = GPIO_MODE_OUTPUT_PP;
    s.Pull      = GPIO_NOPULL;
    s.Speed     = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &s);

    s.Pin       = GPIO_PIN_5;
    s.Mode      = GPIO_MODE_INPUT;
    s.Pull      = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC, &s);

    /* 上电复位 */
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, GPIO_PIN_RESET);
    HAL_Delay(200);

    /* 自动检测 10Hz/80Hz 模式 */
    uint32_t t0 = HAL_GetTick();
    while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5)) {
        if (HAL_GetTick() - t0 > 300) { g_rate_ms = 100; return; }
    }
    for (int j = 0; j < 25; j++) pulse_sck();
    t0 = HAL_GetTick();

    while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5)) {
        if (HAL_GetTick() - t0 > 300) break;
    }
    for (int j = 0; j < 25; j++) pulse_sck();
    uint32_t t1 = HAL_GetTick();

    uint32_t dt = t1 - t0;
    g_rate_ms = (dt < 30) ? 15 : 100;

    /* 丢弃启动期间不稳定数据 */
    for (int n = 0; n < 3; n++) {
        uint32_t tw = HAL_GetTick();
        while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5)) {
            if (HAL_GetTick() - tw > 200) break;
        }
        if (HAL_GetTick() - tw <= 200) {
            for (int j = 0; j < 25; j++) pulse_sck();
        }
        HAL_Delay(g_rate_ms);
    }
}

/* 单次原始读取 */
int32_t HX711_Feed_Read(void)
{
    uint32_t t0 = HAL_GetTick();
    while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5)) {
        if (HAL_GetTick() - t0 > 200) return 0;
        taskYIELD();
    }

    uint32_t data = 0;
    for (int i = 0; i < 24; i++) {
        pulse_sck();
        data <<= 1;
        if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5)) data |= 1;
    }
    pulse_sck();  /* 第 25 脉冲: 选择通道 + 增益 */
    if (data & 0x800000) data |= 0xFF000000;
    return (int32_t)data;
}

/* 去皮 */
void HX711_Feed_Tare(uint8_t times)
{
    int64_t sum = 0;
    int     cnt = 0;
    for (uint8_t i = 0; i < times; i++) {
        uint32_t t0 = HAL_GetTick();
        while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5)) {
            if (HAL_GetTick() - t0 > 200) goto done;
            taskYIELD();
        }
        uint32_t data = 0;
        for (int j = 0; j < 24; j++) {
            pulse_sck();
            data <<= 1;
            if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5)) data |= 1;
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

/* 获取饲料重量(g) */
int32_t HX711_Feed_GetWeight(void)
{
    int32_t raw = HX711_Feed_Read();
    if (raw == 0) return -1;
    int32_t w = (int32_t)((raw - g_tare) / g_scale);
    return (w < 0) ? 0 : w;
}

int32_t HX711_Feed_GetTareOffset(void)      { return g_tare; }
void    HX711_Feed_SetScale(float s)        { if (s > 0.01f) g_scale = s; }
float   HX711_Feed_GetScale(void)           { return g_scale; }
