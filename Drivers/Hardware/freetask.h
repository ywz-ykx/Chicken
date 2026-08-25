/**
 * @file        freetask.h
 * @brief       FreeRTOS 任务管理头文件
 */
#ifndef FREETASK_H
#define FREETASK_H
#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>

void Start_task(void);

/* 共享传感器数据结构 */
typedef struct {
    float    temp;       /* 温度 (℃) */
    float    humi;       /* 湿度 (%RH) */
    int32_t  weight;     /* 体重 (g) */
    char     rfid_label[8];  /* RFID 脚环编号 */
} sensor_data_t;

/* 线程安全读取共享数据（互斥锁保护） */
void sensor_get_snapshot(sensor_data_t *out);

/* MLX90640 体表温度 - 跨任务共享: MLX 任务写入, LVGL 任务读取 */
extern volatile float g_mlx_body_temp;
extern volatile int   g_mlx_body_updated;

#endif
