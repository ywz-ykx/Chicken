/**
 * @file        mlx90640.h
 * @brief       MLX90640 软件 I2C 驱动 (PB8/PB9, 地址 0x33)
 */
#ifndef __MLX90640_H
#define __MLX90640_H

#include "stm32h7xx_hal.h"
#include <stdint.h>

void mlx90640_init(void);

int MLX90640_I2CRead (uint8_t slaveAddr, uint16_t startAddress,
                      uint16_t nWords, uint16_t *data);
int MLX90640_I2CWrite(uint8_t slaveAddr, uint16_t writeAddress,
                      uint16_t data);

#endif
