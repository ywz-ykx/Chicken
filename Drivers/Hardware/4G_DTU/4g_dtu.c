/**
 * @file        4g_dtu.c
 * @brief       4G DTU 华为云上报驱动 - USART2, 115200bps
 *              PA3=RX(AF7), PD5=TX(AF7), 透传模式
 *
 *  服务器统一 JSON 格式:
 *  {
 *    "rfid": <number>,         散养: 脚环编号(如3), 笼养: 0
 *    "weight": <float>,        散养: 个体体重(g), 笼养: 饲料重量(g)
 *    "temp": <float>,          环境温度
 *    "humi": <float>,          环境湿度
 *    "C_temp": <float>,        体表温度
 *    "NH3": <float>,           氨气浓度
 *    "coop_id": "<string>",    散养: "", 笼养: "COOP001"
 *    "chicken_count": <int>,   散养: 0, 笼养: 500
 *    "temp_abnormal": <bool>,  体温异常标志
 *    "feed_amount": <float>    散养: 0, 笼养: 饲料量(g)
 *  }
 */
#include "4g_dtu.h"
#include "ui_monitor.h"
#include "freetask.h"
#include <stdio.h>
#include <string.h>

extern volatile float g_mlx_body_temp;
extern volatile float g_nh3_ppm;

static UART_HandleTypeDef huart2_dtu;

/* ======================== USART2 硬件初始化 ======================== */
static void MX_USART2_DTU_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    gpio.Pin       = GPIO_PIN_3;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &gpio);

    gpio.Pin       = GPIO_PIN_5;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOD, &gpio);

    huart2_dtu.Instance          = USART2;
    huart2_dtu.Init.BaudRate     = 115200;
    huart2_dtu.Init.WordLength   = UART_WORDLENGTH_8B;
    huart2_dtu.Init.StopBits     = UART_STOPBITS_1;
    huart2_dtu.Init.Parity       = UART_PARITY_NONE;
    huart2_dtu.Init.Mode         = UART_MODE_TX_RX;
    huart2_dtu.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart2_dtu.Init.OverSampling = UART_OVERSAMPLING_16;
    huart2_dtu.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    huart2_dtu.Init.ClockPrescaler = UART_PRESCALER_DIV1;
    huart2_dtu.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    if (HAL_UART_Init(&huart2_dtu) != HAL_OK) {
        printf("[DTU] USART2 init failed!\r\n");
        return;
    }
    printf("[DTU] USART2 init OK (PA3=RX, PD5=TX, AF7, 115200)\r\n");
}

void dtu_init(UART_HandleTypeDef *huart)
{
    (void)huart;
    MX_USART2_DTU_Init();
}

/* ======================== 通用发送 ======================== */
static void dtu_tx(const char *json)
{
    printf("[DTU] TX: %s", json);
    HAL_UART_Transmit(&huart2_dtu, (uint8_t *)json, strlen(json), 2000);
    printf("[DTU] sent OK\r\n");
}

/* ======================== 辅助: float 拆整数+小数1位 ======================== */
static void split_float(float val, int *i, int *d)
{
    *i = (int)val;
    *d = (int)((val - *i) * 10.0f + 0.5f);
    if (*d < 0) *d = 0;
    if (*d >= 10) { *d = 0; (*i)++; }
}

/* ======================== 构建统一 JSON 并发送 (带 services 包装) ======================== */
static void dtu_send_unified(const char *rfid, int weight, float body_temp,
                              const char *coop_id, int chicken_count,
                              int temp_abnormal, float feed_amount)
{
    sensor_data_t s;
    sensor_get_snapshot(&s);

    int ti, td, hi, hd, ni, nd, bi, bd;
    split_float(s.temp,     &ti, &td);
    split_float(s.humi,     &hi, &hd);
    split_float(g_nh3_ppm,  &ni, &nd);
    split_float(body_temp,  &bi, &bd);

    /* feed_amount 拆分 */
    int fi, fd;
    split_float(feed_amount, &fi, &fd);

    char json[512];
    snprintf(json, sizeof(json),
        "{\"services\":[{\"service_id\":\"smart_chicken\",\"properties\":"
        "{\"rfid\":\"%s\",\"weight\":%d,\"temp\":%d.%d,\"humi\":%d.%d,"
        "\"C_temp\":%d.%d,\"NH3\":%d.%d,"
        "\"coop_id\":\"%s\",\"chicken_count\":%d,"
        "\"temp_abnormal\":%s,\"feed_amount\":%d.%d}}]}\r\n",
        rfid,
        weight,
        ti, td, hi, hd,
        bi, bd, ni, nd,
        coop_id,
        chicken_count,
        temp_abnormal ? "true" : "false",
        fi, fd);

    dtu_tx(json);
}

/* ======================== 手动上传 (测试用, 自动判断模式) ======================== */
void dtu_send_json(void)
{
    int mode = ui_monitor_get_mode();
    sensor_data_t s;
    sensor_get_snapshot(&s);

    char rfid_str[16];
    char *label = ui_monitor_get_rfid_label();
    if (label && label[0] && label[0] != '-')
        snprintf(rfid_str, sizeof(rfid_str), "%s", label);
    else
        snprintf(rfid_str, sizeof(rfid_str), "---");

    /* 散养: coop_id="", chicken_count=0, feed_amount=0 */
    /* 笼养: coop_id="COOP001", chicken_count=500, feed_amount=饲料重量 */
    const char *coop = (mode == 1) ? "COOP001" : "";
    int chicken_cnt = (mode == 1) ? 500 : 0;
    int feed = (mode == 1) ? (int)(s.weight >= 0 ? s.weight : 0) : 0;

    /* temp_abnormal: 体表温度 > 42°C 或 < 30°C 视为异常 */
    int abnormal = (g_mlx_body_temp > 42.0f || (g_mlx_body_temp > 1.0f && g_mlx_body_temp < 30.0f)) ? 1 : 0;

    dtu_send_unified(rfid_str, (int)(s.weight >= 0 ? s.weight : 0), g_mlx_body_temp,
                     coop, chicken_cnt, abnormal, (float)feed);
}

/* ======================== 散养自动上传 (RFID 触发) ======================== */
void dtu_send_chicken(const char *rfid, int weight, float body_temp)
{
    /* temp_abnormal: 体表温度 > 42°C 或 < 30°C 视为异常 */
    int abnormal = (body_temp > 42.0f || (body_temp > 1.0f && body_temp < 30.0f)) ? 1 : 0;
    dtu_send_unified(rfid, weight, body_temp, "", 0, abnormal, 0.0f);
}

/* ======================== 笼养自动上传 (定时触发) ======================== */
void dtu_send_cage(int feed_weight, int chicken_count)
{
    dtu_send_unified("0", feed_weight, 0.0f, "COOP001", chicken_count, 0, (float)feed_weight);
}

/* ======================== 环境数据上传 (带 services 包装) ======================== */
void dtu_send_env(float temp, float humi, float nh3)
{
    int ti, td, hi, hd, ni, nd;
    split_float(temp, &ti, &td);
    split_float(humi, &hi, &hd);
    split_float(nh3,  &ni, &nd);

    char json[256];
    snprintf(json, sizeof(json),
        "{\"services\":[{\"service_id\":\"smart_chicken\",\"properties\":"
        "{\"temp\":%d.%d,\"humi\":%d.%d,\"NH3\":%d.%d}}]}\r\n",
        ti, td, hi, hd, ni, nd);

    dtu_tx(json);
}
