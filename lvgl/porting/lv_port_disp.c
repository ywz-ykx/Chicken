/**
 * @file lv_port_disp.c
 * @brief LVGL显示驱动移植 - STM32H743 LTDC RGB565 800x480
 */

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_disp.h"
#include "./Hardware/LCD/ltdc.h"

/*********************
 *      DEFINES
 *********************/
#define LCD_WIDTH   800
#define LCD_HEIGHT  480

/* 单缓冲区: 800 x 40 像素 = 64KB, 放在SDRAM帧缓冲之后 */
#define BUF_HEIGHT  40
#define BUF_SIZE    (LCD_WIDTH * BUF_HEIGHT)

/* 缓冲区地址 (帧缓冲 0xC0000000 之后留1MB空间) */
#define BUF1_ADDR   0xC0100000

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p);

/**********************
 *  STATIC VARIABLES
 **********************/
static lv_disp_drv_t disp_drv;
static lv_disp_draw_buf_t draw_buf;

/* buf1 放在SDRAM, 不占内部SRAM */
static lv_color_t *buf1 = (lv_color_t *)BUF1_ADDR;

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lv_port_disp_init(void)
{
    /* 初始化SDRAM中的缓冲区为黑色 */
    uint32_t i;
    lv_color_t *p = buf1;
    for (i = 0; i < BUF_SIZE; i++)
    {
        p[i].full = 0x0000;
    }

    /* 初始化绘制缓冲区: 单缓冲 */
    lv_disp_draw_buf_init(&draw_buf, buf1, NULL, BUF_SIZE);

    /* 初始化显示驱动 */
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf  = &draw_buf;
    disp_drv.flush_cb  = disp_flush;
    disp_drv.hor_res   = LCD_WIDTH;
    disp_drv.ver_res   = LCD_HEIGHT;

    /* 注册驱动 */
    lv_disp_drv_register(&disp_drv);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/**
 * LVGL刷新回调 - 通过LTDC DMA2D将像素数据写入显存
 */
static void disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    /* 调用ltdc_color_fill, DMA2D加速写入 */
    ltdc_color_fill(area->x1, area->y1, area->x2, area->y2, (uint16_t *)color_p);

    /* 通知LVGL刷新完成 */
    lv_disp_flush_ready(disp_drv);
}
