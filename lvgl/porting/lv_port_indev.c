/**
 * @file lv_port_indev.c
 * @brief LVGL输入设备移植 - GT9147电容触摸屏
 */

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_indev.h"
#include "./Hardware/TOUCH/touch.h"

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data);

/**********************
 *  STATIC VARIABLES
 **********************/
static lv_indev_drv_t indev_drv;

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lv_port_indev_init(void)
{
    /* 初始化输入设备驱动 */
    lv_indev_drv_init(&indev_drv);
    indev_drv.type   = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touchpad_read;

    /* 注册驱动 */
    lv_indev_drv_register(&indev_drv);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/**
 * LVGL触摸读取回调
 *
 * LVGL通过 lv_timer 轮询调用此函数, 无需额外创建定时器
 */
static void touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;

    /* 扫描触摸状态 */
    tp_dev.scan(0);

    if (tp_dev.sta & TP_PRES_DOWN)
    {
        /* 有触摸按下 */
        last_x = (lv_coord_t)tp_dev.x[0];
        last_y = (lv_coord_t)tp_dev.y[0];
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        /* 释放 */
        data->state = LV_INDEV_STATE_REL;
    }

    data->point.x = last_x;
    data->point.y = last_y;
}
