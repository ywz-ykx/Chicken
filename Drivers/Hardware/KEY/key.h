/**
 * @file        key.h
 * @version     V1.0
 * @brief       按键驱动头文件
 */

#ifndef __KEY_H
#define __KEY_H

#include "./SYSTEM/sys/sys.h"


/******************************************************************************************/
/* 按键引脚定义 */

#define KEY0_GPIO_PORT                  GPIOA
#define KEY0_GPIO_PIN                   GPIO_PIN_1
#define KEY0_GPIO_CLK_ENABLE()          do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)   /* PA 口时钟使能 */

#define WKUP_GPIO_PORT                  GPIOA
#define WKUP_GPIO_PIN                   GPIO_PIN_0
#define WKUP_GPIO_CLK_ENABLE()          do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)   /* PA 口时钟使能 */

#define KEY0        HAL_GPIO_ReadPin(KEY0_GPIO_PORT, KEY0_GPIO_PIN)                   /* 读取 KEY0 引脚 */
#define WK_UP       HAL_GPIO_ReadPin(WKUP_GPIO_PORT, WKUP_GPIO_PIN)                   /* 读取 WKUP 引脚 */

#define KEY0_PRES    1                /* KEY0 按下 */
#define WKUP_PRES    2                /* WK_UP 按下 */

/******************************************************************************************/

void key_init(void);                  /* 按键初始化 */
uint8_t key_scan(uint8_t mode);       /* 按键扫描 */

#endif
