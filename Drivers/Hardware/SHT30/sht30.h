/**
 * @file        sht30.h
 * @brief       SHT30 温湿度传感器驱动 - USART6, 9600 8N1
 */

#ifndef SHT30_H
#define SHT30_H

#include "stm32h7xx_hal.h"

void sht30_init(UART_HandleTypeDef *huart);     /* 初始化 SHT30 */
void sht30_parse(void);                          /* 解析一行传感器数据 */
float sht30_get_temp(void);                      /* 获取温度 (℃) */
float sht30_get_humi(void);                      /* 获取湿度 (%RH) */
void sht30_uart_irq_handler(uint8_t byte);       /* 串口中断字节喂入 */

#endif
