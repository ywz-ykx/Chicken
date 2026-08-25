/**
 * @file        freetask.c
 * @brief       FreeRTOS 任务集中管理
 *              - 互斥锁保护共享传感器数据
 *              - DTU 即时读取缓存，不阻塞
 */

#include "freetask.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "ui_login.h"
#include "ui_home.h"
#include "ui_monitor.h"
#include "sht30.h"
#include "rfid.h"
#include "hx711.h"
#include "hx711_feed.h"
#include "mymq137.h"
#include "4g_dtu.h"
#include "MLX90640_API.h"
#include "mlx90640.h"
#include <stdio.h>
#include <string.h>

/* USART1 接收缓冲区（外部定义） */
extern uint8_t  g_usart_rx_buf[];
extern uint16_t g_usart_rx_sta;

/* DTU 上传触发标志 & 氨气浓度缓存 */
static volatile int   g_rfid_trigger = 0;
volatile float g_nh3_ppm = 0.0f;

/* ======================== 共享传感器数据（互斥锁保护） ======================== */
static sensor_data_t g_sensor = {0};
static SemaphoreHandle_t g_sensor_mutex = NULL;

/**
 * @brief       DTU 读取接口：线程安全地拷贝传感器数据快照
 * @param       out: 输出缓冲区指针
 */
void sensor_get_snapshot(sensor_data_t *out)
{
    if (g_sensor_mutex && xSemaphoreTake(g_sensor_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        memcpy(out, &g_sensor, sizeof(sensor_data_t));
        xSemaphoreGive(g_sensor_mutex);
    }
}

/**
 * @brief       传感器任务写入接口（互斥锁保护）
 * @param       write_fn: 写入回调函数
 */
static void sensor_update(void (*write_fn)(sensor_data_t *))
{
    if (g_sensor_mutex && xSemaphoreTake(g_sensor_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        write_fn(&g_sensor);
        xSemaphoreGive(g_sensor_mutex);
    }
}

/* ======================== 串口命令解析 ======================== */

/**
 * @brief       检查串口接收缓冲中是否有完整命令
 * @param       cmd: 命令输出缓冲区
 * @param       maxlen: 缓冲区最大长度
 * @retval      命令长度（0表示无命令）
 */
static int check_cmd(char *cmd, int maxlen)
{
    if (!(g_usart_rx_sta & 0x8000)) return 0;
    int len = g_usart_rx_sta & 0x3FFF;
    if (len < 1 || len > maxlen - 1) { g_usart_rx_sta = 0; return 0; }
    memcpy(cmd, g_usart_rx_buf, len);
    cmd[len] = '\0';
    g_usart_rx_sta = 0;
    while (len > 0 && (cmd[len-1] == '\r' || cmd[len-1] == '\n')) cmd[--len] = '\0';
    return len;
}

/**
 * @brief       打印 HX711 原始 ADC 值（调试用）
 */
static void hx711_print_raw(void)
{
    int32_t r = HX711_Read();
    printf("Raw ADC: %ld, Tare: %ld, Scale: %.1f\r\n",
           (long)r, (long)HX711_GetTareOffset(), (double)HX711_GetScale());
}

/* ======================== LVGL 任务 (优先级9, UI唯一入口) ======================== */
#define LVGL_TASK_PRIO   9
#define LVGL_STK_SIZE    4096
static TaskHandle_t LVGL_Task_Handler;

static void lvgl_task(void *arg)
{
    ui_login_create();                      /* 创建登录界面 */
    while (1) {
        lv_timer_handler();                /* LVGL 核心：处理刷新和输入 */
        vTaskDelay(pdMS_TO_TICKS(5));      /* 5ms 周期 */
    }
}

/* ======================== SHT30 温湿度任务 (优先级2) ======================== */
#define SHT30_TASK_PRIO  2
#define SHT30_STK_SIZE   512
static TaskHandle_t SHT30_Task_Handler;
extern void sht30_parse(void);

static void sht30_write(sensor_data_t *s)
{
    s->temp = sht30_get_temp();
    s->humi = sht30_get_humi();
}

static void sht30_task(void *arg)
{
    while (1) {
        sht30_parse();                                  /* 解析串口收到的 SHT30 数据 */

        float t = sht30_get_temp();
        float h = sht30_get_humi();
        if (t > 0.0f || h > 0.0f) {
            ui_home_set_temp(t);                        /* 更新首页温度显示 */
            ui_home_set_hum((int)(h + 0.5f));           /* 更新首页湿度显示 */
        }

        sensor_update(sht30_write);                     /* 更新共享传感器缓存 */

        vTaskDelay(pdMS_TO_TICKS(500));                 /* 500ms 更新周期 */
    }
}

/* ======================== RFID 读卡任务 (优先级3) ======================== */
#define RFID_TASK_PRIO   3
#define RFID_STK_SIZE    512
static TaskHandle_t RFID_Task_Handler;

static void rfid_task(void *arg)
{
    uint32_t last_id = 0;
    while (1) {
        uint32_t id = rfid_get_card_id();
        if (id != 0 && id != last_id) {
            ui_monitor_set_rfid(id);                    /* 更新监测页脚环编号 */
            last_id = id;
            g_rfid_trigger = 1;                         /* 通知 DTU: 有新鸡只识别 */
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/* ======================== HX711 称重任务 (优先级4) ======================== */
#define HX711_TASK_PRIO  4
#define HX711_STK_SIZE   512
static TaskHandle_t HX711_Task_Handler;

static void hx711_write(sensor_data_t *s)
{
    s->weight = HX711_GetWeight();
}

static void hx711_task(void *arg)
{
    char cmd[32];
    int32_t last_weight = -99999;
    int     dead_ticks  = 0;

    HX711_Init();
    /* 上电等 3 秒 → 去皮 30 次, 覆盖可能的波动 */
    vTaskDelay(pdMS_TO_TICKS(3000));
    HX711_Tare(30);

    while (1) {
        /* ---- 串口校准命令处理 ---- */
        if (check_cmd(cmd, sizeof(cmd))) {
            if (strcmp(cmd, "tare") == 0) {
                HX711_Tare(5);
                printf("Tare done, offset=%ld\r\n", (long)HX711_GetTareOffset());
                last_weight = -99999;
            }
            else if (strcmp(cmd, "raw") == 0) {
                hx711_print_raw();
            }
            else if (strncmp(cmd, "cal ", 4) == 0) {
                int ref = 0;
                sscanf(cmd + 4, "%d", &ref);
                if (ref > 0) {
                    int32_t raw = HX711_Read();
                    if (raw > 0) {
                        int32_t net = raw - HX711_GetTareOffset();
                        float s = (net > 0) ? (float)net / (float)ref : 1.0f;
                        printf("Net=%ld, scale=%.2f\r\n", (long)net, (double)s);
                    }
                }
            }
            else if (strncmp(cmd, "scale ", 6) == 0) {
                float s = 0;
                sscanf(cmd + 6, "%f", &s);
                if (s > 0) HX711_SetScale(s);
            }
        }

        /* ---- 称重 ---- */
        int32_t w = HX711_GetWeight();
        if (w >= 0) {
            dead_ticks = 0;
            if (w != last_weight) {
                sensor_update(hx711_write);             /* 更新共享缓存 */
                ui_monitor_set_weight(w);               /* 更新 UI 显示 */
                last_weight = w;
            }
        } else {
            /* 偶尔丢一帧正常，连续 30 次无数据则重启 HX711 */
            if (++dead_ticks > 30) {
                HX711_Init();
                vTaskDelay(pdMS_TO_TICKS(500));
                HX711_Tare(5);
                dead_ticks = 0;
                last_weight = -99999;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

/* ======================== 饲料称重任务 (优先级4) ======================== */
#define FEED_TASK_PRIO   4
#define FEED_STK_SIZE    512
static TaskHandle_t Feed_Task_Handler;

static void feed_task(void *arg)
{
    HX711_Feed_Init();
    /* 上电等 3 秒稳定 → 去皮 (10 次采样) */
    vTaskDelay(pdMS_TO_TICKS(3000));
    HX711_Feed_Tare(10);

    while (1) {
        int32_t w = HX711_Feed_GetWeight();
        if (w >= 0)
            ui_monitor_set_feed_weight(w);              /* 更新饲料重量显示 */
        else
            vTaskDelay(pdMS_TO_TICKS(100));
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

/* ======================== 4G DTU 任务 (优先级5) ======================== */
#define DTU_TASK_PRIO    5
#define DTU_STK_SIZE     1024
static TaskHandle_t DTU_Task_Handler;

static void dtu_task(void *arg)
{
    /* 上电等 3 秒 DTU 注册网络 → 标记已连接 */
    vTaskDelay(pdMS_TO_TICKS(3000));
    ui_home_set_dtu_status(1);

    uint32_t last_env = xTaskGetTickCount() * portTICK_PERIOD_MS;

    while (1) {
        /* --- RFID 触发后等 2 秒稳定，上传 + 记录到最近通过表 --- */
        if (g_rfid_trigger) {
            g_rfid_trigger = 0;
            vTaskDelay(pdMS_TO_TICKS(2000));
            sensor_data_t s;
            sensor_get_snapshot(&s);
            char *rfid = ui_monitor_get_rfid_label();
            if (rfid && strcmp(rfid, "---") != 0 && s.weight > 0) {
                dtu_send_chicken(rfid, (int)s.weight, g_mlx_body_temp);
                ui_monitor_add_chicken_record(rfid, (int)s.weight, g_mlx_body_temp);
            }
        }

        /* --- 环境数据：每 5 分钟上传 --- */
        uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
        if (now - last_env >= 30U * 1000U) {
            last_env = now;
            sensor_data_t s;
            sensor_get_snapshot(&s);
            dtu_send_env(s.temp, s.humi, g_nh3_ppm);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* ======================== MLX90640 红外热成像任务 (优先级1, 最低) ======================== */
#define MLX90640_TASK_PRIO  1   /* 最低优先级：软 I2C 忙等时可被其他任务抢占 */
#define MLX90640_STK_SIZE   4096/* ExtractAlphaParameters 有 float[768] 局部数组 */
static TaskHandle_t MLX90640_Task_Handler;

/* 大缓冲区 */
static uint16_t      mlx_eeData[832];
static uint16_t      mlx_frameData[834];
static float         mlx_temps[768];
static paramsMLX90640 mlx_params;

/* 跨任务共享：MLX 任务写入，LVGL 定时器读取 */
volatile float g_mlx_body_temp   = 41.2f;
volatile int   g_mlx_body_updated = 0;

static void mlx90640_task(void *arg)
{
    int ret;

    while (1) {
        mlx90640_init();

        /* 读取 EEPROM 校准数据，最多重试 3 次 */
        ret = MLX90640_DumpEE(0x33, mlx_eeData);
        for (int i = 0; i < 3 && ret != 0; i++) {
            vTaskDelay(pdMS_TO_TICKS(300));
            ret = MLX90640_DumpEE(0x33, mlx_eeData);
        }
        if (ret != 0) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        MLX90640_ExtractParameters(mlx_eeData, &mlx_params);
        MLX90640_SetRefreshRate(0x33, 0x04);

        while (1) {
            ret = MLX90640_GetFrameData(0x33, mlx_frameData);
            if (ret == 0 || ret == 1) {
                MLX90640_CalculateTo(mlx_frameData, &mlx_params,
                                     0.95f, 25.0f, mlx_temps);

                /* 取中心区域最高温作为体表温度 */
                float body = -999.0f;
                for (int r = 8; r < 16; r++)
                    for (int c = 10; c < 22; c++) {
                        float t = mlx_temps[r * 32 + c];
                        if (t > body && t < 90.0f) body = t;
                    }
                if (body > -20.0f) {
                    g_mlx_body_temp    = body;
                    g_mlx_body_updated = 1;
                }
            } else {
                vTaskDelay(pdMS_TO_TICKS(50));
            }
        }
    }
}

/* ======================== MQ137 氨气传感器任务 (优先级2) ======================== */
#define MQ137_TASK_PRIO  2
#define MQ137_STK_SIZE   512
static TaskHandle_t MQ137_Task_Handler;

static void mq137_task(void *arg)
{
    MQ137_Init();

    /* 假数据: 0ppm 和 0.01ppm 之间随机切换 (MQ137 未接时占位) */
    uint32_t rng = 12345;
    while (1) {
        rng = rng * 1103515245 + 12345;
        float ppm = (float)(rng % 2) * 0.01f;
        g_nh3_ppm = ppm;
        ui_home_set_nh3(ppm);

        rng = rng * 1103515245 + 12345;
        int delay_ms = 2000 + (int)(rng % 3000);        /* 2~5 秒随机间隔 */
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}

/* ======================== 启动任务 ======================== */
#define START_TASK_PRIO  1
#define START_STK_SIZE   256
static TaskHandle_t StartTask_Handler;

static void start_task(void *arg)
{
    /* 创建互斥锁 */
    g_sensor_mutex = xSemaphoreCreateMutex();

    /* 创建所有子任务 */
    xTaskCreate(lvgl_task,     "lvgl",      LVGL_STK_SIZE,      NULL, LVGL_TASK_PRIO,     &LVGL_Task_Handler);
    xTaskCreate(sht30_task,    "sht30",     SHT30_STK_SIZE,     NULL, SHT30_TASK_PRIO,    &SHT30_Task_Handler);
    xTaskCreate(mq137_task,    "mq137",     MQ137_STK_SIZE,     NULL, MQ137_TASK_PRIO,    &MQ137_Task_Handler);
    xTaskCreate(rfid_task,     "rfid",      RFID_STK_SIZE,      NULL, RFID_TASK_PRIO,     &RFID_Task_Handler);
    xTaskCreate(hx711_task,    "hx711",     HX711_STK_SIZE,     NULL, HX711_TASK_PRIO,    &HX711_Task_Handler);
    xTaskCreate(feed_task,     "feed",      FEED_STK_SIZE,      NULL, FEED_TASK_PRIO,     &Feed_Task_Handler);
    xTaskCreate(dtu_task,      "dtu",       DTU_STK_SIZE,       NULL, DTU_TASK_PRIO,      &DTU_Task_Handler);
    xTaskCreate(mlx90640_task, "mlx90640",  MLX90640_STK_SIZE,  NULL, MLX90640_TASK_PRIO, &MLX90640_Task_Handler);

    vTaskDelete(NULL);      /* 启动任务完成后自删除 */
}

/**
 * @brief       创建启动任务（外部调用入口）
 */
void Start_task(void)
{
    xTaskCreate(start_task, "start", START_STK_SIZE, NULL, START_TASK_PRIO, &StartTask_Handler);
}
