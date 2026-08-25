/**
 * @file        key.c
 * @version     V1.0
 * @brief       按键驱动
 */

#include "./Hardware/KEY/key.h"
#include "./SYSTEM/delay/delay.h"


/**
 * @brief       按键初始化
 * @param       无
 * @retval      无
 */
void key_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;
    KEY0_GPIO_CLK_ENABLE();                                 /* KEY0 时钟使能 */
    WKUP_GPIO_CLK_ENABLE();                                 /* WKUP 时钟使能 */

    gpio_init_struct.Pin = KEY0_GPIO_PIN;                   /* KEY0 引脚 */
    gpio_init_struct.Mode = GPIO_MODE_INPUT;                /* 输入模式 */
    gpio_init_struct.Pull = GPIO_PULLDOWN;                  /* 下拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;          /* 高速 */
    HAL_GPIO_Init(KEY0_GPIO_PORT, &gpio_init_struct);       /* 初始化 KEY0: 下拉输入 */

    gpio_init_struct.Pin = WKUP_GPIO_PIN;                   /* WKUP 引脚 */
    gpio_init_struct.Mode = GPIO_MODE_INPUT;                /* 输入模式 */
    gpio_init_struct.Pull = GPIO_PULLDOWN;                  /* 下拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;          /* 高速 */
    HAL_GPIO_Init(WKUP_GPIO_PORT, &gpio_init_struct);       /* 初始化 WKUP: 下拉输入 */
}

/**
 * @brief       按键扫描函数
 * @note        响应优先级 (同时按下多个按键): WK_UP > KEY0
 * @param       mode: 0 / 1
 *   @arg       0: 不支持连续按 (按下不松开时只返回一次键值)
 *   @arg       1: 支持连续按 (按下不松开时每次调用都返回键值)
 * @retval      键值:
 *              KEY0_PRES (1): KEY0 按下
 *              WKUP_PRES (2): WKUP 按下
 */
uint8_t key_scan(uint8_t mode)
{
    static uint8_t key_up = 1;  /* 按键松开标志 */
    uint8_t keyval = 0;

    if (mode) key_up = 1;       /* 支持连按 */

    if (key_up && (KEY0 == 1 || WK_UP == 1))  /* 按键松开标志为1, 且有任意按键按下 */
    {
        delay_ms(10);           /* 去抖动 */
        key_up = 0;

        if (KEY0 == 1)  keyval = KEY0_PRES;

        if (WK_UP == 1) keyval = WKUP_PRES;
    }
    else if (KEY0 == 0 && WK_UP == 0)         /* 无按键按下, 标记按键松开 */
    {
        key_up = 1;
    }

    return keyval;              /* 返回键值 */
}
