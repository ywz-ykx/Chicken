/**
 * @file        4g_dtu.h
 * @brief       4G DTU 华为云上报驱动 - USART2, 115200bps
 *              PA3=RX(AF7), PD5=TX(AF7), 透传模式
 */
#ifndef __4G_DTU_H
#define __4G_DTU_H

#include "stm32h7xx_hal.h"

void dtu_init(UART_HandleTypeDef *huart);

/* 手动测试上传 (自动判断模式) */
void dtu_send_json(void);

/* 散养自动上传: 脚环号 + 体重(g) + 体表温度 */
void dtu_send_chicken(const char *rfid, int weight, float body_temp);

/* 笼养自动上传: 饲料重量(g) + 鸡只数量 */
void dtu_send_cage(int feed_weight, int chicken_count);

/* 环境数据上传 (保留兼容) */
void dtu_send_env(float temp, float humi, float nh3);

#endif
