/**
 * @file        delay.h
 * @version     V1.1
 * @brief       SysTick-based delay functions (microsecond and millisecond)
 *              Provides delay_init, delay_us, and delay_ms.
 */

#ifndef __DELAY_H
#define __DELAY_H

#include "./SYSTEM/sys/sys.h"


/******************************************************************************************/

void delay_init(uint16_t sysclk);   /* Initialize delay function */
void delay_ms(uint16_t nms);        /* Millisecond delay */
void delay_us(uint32_t nus);        /* Microsecond delay */

void HAL_Delay(uint32_t Delay);     /* HAL library delay override (required for SDIO) */

#endif
