/**
 * @file        hx711_feed.h
 * @brief       HX711 饲料称重传感器驱动 (第二路)
 *              PC4=SCK, PC5=DT
 */
#ifndef __HX711_FEED_H
#define __HX711_FEED_H

#include <stdint.h>
#include "stm32h7xx_hal.h"

void    HX711_Feed_Init(void);               /* 初始化第二路 HX711 */
int32_t HX711_Feed_Read(void);               /* 读取原始 ADC 值 */
void    HX711_Feed_Tare(uint8_t times);      /* 去皮 */
int32_t HX711_Feed_GetWeight(void);          /* 获取饲料重量(g) */
int32_t HX711_Feed_GetTareOffset(void);       /* 获取皮重偏移 */
void    HX711_Feed_SetScale(float scale);     /* 设置比例系数 */
float   HX711_Feed_GetScale(void);           /* 获取比例系数 */

#endif
