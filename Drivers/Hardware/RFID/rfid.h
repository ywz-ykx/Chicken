/**
 * @file        rfid.h
 * @brief       RFID 读卡器驱动 - USART3, 9600 8N1
 *              数据帧: 04 0C 02 30 00 XX XX XX XX YY ZZ (12 字节)
 */

#ifndef RFID_H
#define RFID_H

#include "stm32h7xx_hal.h"

void rfid_init(UART_HandleTypeDef *huart);       /* 初始化 RFID 读卡器 */
uint32_t rfid_get_card_id(void);                  /* 获取卡号（读后清空） */
void rfid_uart_irq_handler(uint8_t byte);          /* 串口中断字节喂入 */

#endif
