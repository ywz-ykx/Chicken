/**
 * @file        hx711.h
 * @brief       HX711 称重传感器驱动
 *              PC3=DT(输入), PC2=SCK(输出)
 */

#ifndef __HX711_H
#define __HX711_H

#include <stdint.h>
#include "stm32h7xx_hal.h"

void    HX711_Init(void);               /* 初始化 HX711, 自动检测 10Hz/80Hz 模式 */
int32_t HX711_Read(void);               /* 读取原始 ADC 值 */
void    HX711_Tare(uint8_t times);      /* 去皮 (times 次取均值) */
int32_t HX711_GetWeight(void);          /* 获取重量(g) = (原始值-皮重)/系数 */
int32_t HX711_GetTareOffset(void);       /* 获取皮重偏移 */
void    HX711_SetTareOffset(int32_t offset);  /* 设置皮重偏移 */
void    HX711_SetScale(float scale);     /* 设置比例系数 */
float   HX711_GetScale(void);           /* 获取比例系数 */

#endif
