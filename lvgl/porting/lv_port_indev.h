/**
 * @file        lv_port_indev.h
 * @brief       LVGL 输入设备驱动移植头文件
 */

#ifndef LV_PORT_INDEV_H
#define LV_PORT_INDEV_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void lv_port_indev_init(void);  /* 初始化 LVGL 输入设备驱动 */

#ifdef __cplusplus
}
#endif

#endif /* LV_PORT_INDEV_H */
