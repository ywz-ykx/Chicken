/**
 * @file        ui_home.h
 * @brief       首页界面头文件
 */
#ifndef UI_HOME_H
#define UI_HOME_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void ui_home_create(void);                  /* 创建首页界面 */
void ui_home_set_temp(float temp);          /* 设置温度显示值 */
void ui_home_set_hum(int hum);              /* 设置湿度显示值 */
void ui_home_set_nh3(float ppm);            /* 设置氨气浓度显示值 */
void ui_home_set_weight(int grams);         /* 设置体重显示值 */
void ui_home_set_dtu_status(int connected); /* 设置 4G 连接状态 */
void ui_home_set_date(int year, int month, int day); /* 4G 网络授时校准日期 */

#ifdef __cplusplus
}
#endif

#endif
