/**
 * @file        lv_port_disp.h
 * @brief       LVGL 显示驱动移植头文件
 */

#ifndef LV_PORT_DISP_H
#define LV_PORT_DISP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void lv_port_disp_init(void);   /* 初始化 LVGL 显示驱动 */

#ifdef __cplusplus
}
#endif

#endif /* LV_PORT_DISP_H */
