/**
 * @file        main.c
 * @version     V1.3
 * @brief       主程序入口 - LTDC RGB + LVGL + FreeRTOS
 */

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./Hardware/MPU/mpu.h"
#include "./Hardware/SDRAM/sdram.h"
#include "./Hardware/LCD/lcd.h"
#include "./Hardware/TOUCH/touch.h"

#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "sht30.h"
#include "rfid.h"
#include "4g_dtu.h"
#include "freetask.h"

/**
 * @brief       FreeRTOS 空闲任务内存分配（静态方式）
 */
void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize)
{
    static StaticTask_t idle_task_tcb;
    static StackType_t  idle_task_stack[configMINIMAL_STACK_SIZE];
    *ppxIdleTaskTCBBuffer   = &idle_task_tcb;
    *ppxIdleTaskStackBuffer = idle_task_stack;
    *pulIdleTaskStackSize   = configMINIMAL_STACK_SIZE;
}

/**
 * @brief       FreeRTOS 定时器任务内存分配（静态方式）
 */
void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize)
{
    static StaticTask_t timer_task_tcb;
    static StackType_t  timer_task_stack[configTIMER_TASK_STACK_DEPTH];
    *ppxTimerTaskTCBBuffer   = &timer_task_tcb;
    *ppxTimerTaskStackBuffer = timer_task_stack;
    *pulTimerTaskStackSize   = configTIMER_TASK_STACK_DEPTH;
}

/**
 * @brief       FreeRTOS 栈溢出钩子函数
 */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    while (1);
}

/**
 * @brief       主函数
 *             1. 系统时钟、Cache、延时、串口初始化
 *             2. MPU 内存保护、SDRAM、LCD、触摸初始化
 *             3. LVGL 显示与输入驱动注册
 *             4. 传感器驱动初始化
 *             5. 创建 FreeRTOS 任务并启动调度器
 */
int main(void)
{
    sys_cache_enable();             /* 使能 I-Cache 和 D-Cache */
    HAL_Init();                     /* HAL 库初始化 */
    sys_stm32_clock_init(192, 5, 2, 4);  /* 配置系统时钟: 480MHz */
    delay_init(480);                /* 延时函数初始化 */
    usart_init(115200);             /* 串口1初始化, 115200bps */
    mpu_memory_protection();        /* MPU 内存保护配置 */
    sdram_init();                   /* SDRAM 初始化 */
    lcd_init();                     /* LCD 初始化 */
    tp_dev.init();                   /* 触摸屏初始化 */

    lv_init();                      /* LVGL 初始化 */
    lv_port_disp_init();            /* 注册 LVGL 显示驱动 */
    lv_port_indev_init();           /* 注册 LVGL 输入驱动 */

    sht30_init(NULL);               /* SHT30 温湿度传感器初始化 */
    rfid_init(NULL);                /* RFID 读卡器初始化 */
    dtu_init(NULL);                 /* 4G DTU 模块初始化 */

    Start_task();                   /* 创建所有 FreeRTOS 任务 */
    vTaskStartScheduler();          /* 启动 FreeRTOS 调度器 */

    while (1);                      /* 不会执行到这里 */
}
