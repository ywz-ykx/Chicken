/**
 * @file        ui_monitor.h
 * @brief       监测系统界面 (散养单通道)
 */
#ifndef UI_MONITOR_H
#define UI_MONITOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

lv_obj_t *ui_monitor_create(lv_obj_t *parent);

/* 传感器更新 */
void ui_monitor_set_rfid(uint32_t card_id);
void ui_monitor_set_weight(int grams);
void ui_monitor_set_body_temp(float temp);
void ui_monitor_set_feed_weight(int grams);

/* RFID */
char *ui_monitor_get_rfid_label(void);

/* 最近通过的鸡只 */
void ui_monitor_add_chicken_record(const char *rfid, int weight, float temp);

/* 上传模式: 固定返回 0 (散养实时上传) */
int  ui_monitor_get_mode(void);

#ifdef __cplusplus
}
#endif

#endif
