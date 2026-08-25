/**
 * @file        mymq137.h
 * @brief       MQ137 氨气传感器驱动
 *              AO=PA5 (ADC1_INP5), DO=PA7 (GPIO 输入, 阈值报警)
 */
#ifndef __MYMQ137_H
#define __MYMQ137_H

#include "stm32h7xx_hal.h"
#include <stdint.h>

void MQ137_Init(void);              /* 初始化 MQ137 (ADC1 + GPIO) */
int  MQ137_ReadPPM(void);           /* 读取氨气浓度 (ppm) */

#endif
