/**
 * @file        ltdc.h
 * @version     V1.0
 * @brief       LTDC (LCD-TFT Display Controller) driver
 */

#ifndef __LTDC_H
#define __LTDC_H

#include "./SYSTEM/sys/sys.h"


/* Select whether to use 8-inch 800x1280 RGB panel
 * 0: Not using 8-inch RGB panel
 * 1: Using 8-inch RGB panel
 */
#define RGB_80_8001280       0     /* Default: not using 8-inch 800x1280 RGB panel */


/* LCD LTDC key parameters */
typedef struct
{
    uint32_t pwidth;       /* LTDC panel width (fixed, does not change with orientation; 0 = no RGB panel) */
    uint32_t pheight;      /* LTDC panel height (fixed, does not change with orientation) */
    uint16_t hsw;          /* Horizontal sync width */
    uint16_t vsw;          /* Vertical sync width */
    uint16_t hbp;          /* Horizontal back porch */
    uint16_t vbp;          /* Vertical back porch */
    uint16_t hfp;          /* Horizontal front porch */
    uint16_t vfp;          /* Vertical front porch */
    uint8_t activelayer;   /* Active layer: 0/1 */
    uint8_t dir;           /* 0: vertical; 1: horizontal */
    uint16_t width;        /* LTDC width */
    uint16_t height;       /* LTDC height */
    uint32_t pixsize;      /* Bytes per pixel */
    uint8_t pixformat;     /* Pixel color format */
}_ltdc_dev;

extern _ltdc_dev lcdltdc;                     /* LCD LTDC parameters */
extern LTDC_HandleTypeDef g_ltdc_handle;      /* LTDC handle */
extern DMA2D_HandleTypeDef g_dma2d_handle;    /* DMA2D handle */


#define LTDC_PIXFORMAT_ARGB8888      0X00     /* ARGB8888 format */
#define LTDC_PIXFORMAT_RGB888        0X01     /* RGB888 format */
#define LTDC_PIXFORMAT_RGB565        0X02     /* RGB565 format */
#define LTDC_PIXFORMAT_ARGB1555      0X03     /* ARGB1555 format */
#define LTDC_PIXFORMAT_ARGB4444      0X04     /* ARGB4444 format */
#define LTDC_PIXFORMAT_L8            0X05     /* L8 format */
#define LTDC_PIXFORMAT_AL44          0X06     /* AL44 format */
#define LTDC_PIXFORMAT_AL88          0X07     /* AL88 format */

/******************************************************************************************/
/* LTDC_DE/VSYNC/HSYNC/CLK/BL/RST pin definitions
 * R0~R7, G0~G7, B0~B7 are defined directly in ltcd_init due to their large number.
 * When porting, only these 6 signals need to be modified, plus the RGB pin definitions in ltcd_init.
 */

#define LTDC_DE_GPIO_PORT               GPIOF
#define LTDC_DE_GPIO_PIN                GPIO_PIN_10
#define LTDC_DE_GPIO_CLK_ENABLE()       do{ __HAL_RCC_GPIOF_CLK_ENABLE(); }while(0)

#define LTDC_VSYNC_GPIO_PORT            GPIOI
#define LTDC_VSYNC_GPIO_PIN             GPIO_PIN_9
#define LTDC_VSYNC_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOI_CLK_ENABLE(); }while(0)

#define LTDC_HSYNC_GPIO_PORT            GPIOI
#define LTDC_HSYNC_GPIO_PIN             GPIO_PIN_10
#define LTDC_HSYNC_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOI_CLK_ENABLE(); }while(0)

#define LTDC_CLK_GPIO_PORT              GPIOG
#define LTDC_CLK_GPIO_PIN               GPIO_PIN_7
#define LTDC_CLK_GPIO_CLK_ENABLE()      do{ __HAL_RCC_GPIOG_CLK_ENABLE(); }while(0)

#define LTDC_BL_GPIO_PORT               GPIOB
#define LTDC_BL_GPIO_PIN                GPIO_PIN_14
#define LTDC_BL_GPIO_CLK_ENABLE()       do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)

#define LTDC_RST_GPIO_PORT              GPIOD
#define LTDC_RST_GPIO_PIN               GPIO_PIN_11
#define LTDC_RST_GPIO_CLK_ENABLE()      do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)


/* Pixel color format: typically RGB565 */
#define LTDC_PIXFORMAT           LTDC_PIXFORMAT_RGB565

/* Default layer background color */
#define LTDC_BACKLAYERCOLOR      0X00000000

/* LTDC frame buffer base address, located in SDRAM */
#define LTDC_FRAME_BUF_ADDR      0XC0000000

/* LTDC backlight control macro */
#define LTDC_BL(x)      do{ x ? \
                            HAL_GPIO_WritePin(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN, GPIO_PIN_SET) : \
                            HAL_GPIO_WritePin(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN, GPIO_PIN_RESET); \
                        }while(0)

/* LTDC reset macro */
#define LTDC_RST(x)     do{ x ? \
                            HAL_GPIO_WritePin(LTDC_RST_GPIO_PORT, LTDC_RST_GPIO_PIN, GPIO_PIN_SET) : \
                            HAL_GPIO_WritePin(LTDC_RST_GPIO_PORT, LTDC_RST_GPIO_PIN, GPIO_PIN_RESET); \
                        }while(0)

/******************************************************************************************/

void ltdc_switch(uint8_t sw);                                                                                   /* LTDC on/off */
void ltdc_layer_switch(uint8_t layerx, uint8_t sw);                                                             /* Layer on/off */
void ltdc_select_layer(uint8_t layerx);                                                                         /* Select layer */
void ltdc_display_dir(uint8_t dir);                                                                             /* LTDC display orientation */
void ltdc_draw_point(uint16_t x, uint16_t y, uint32_t color);                                                   /* LTDC draw pixel */
uint32_t ltdc_read_point(uint16_t x, uint16_t y);                                                               /* LTDC read pixel */
void ltdc_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color);                             /* Rectangle solid fill, DMA2D accelerated */
void ltdc_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color);                      /* Rectangle color fill, DMA2D accelerated */
void ltdc_clear(uint32_t color);                                                                                /* LTDC clear screen */
uint8_t ltdc_clk_set(uint32_t pll3n, uint32_t pll3m, uint32_t pll3r);                                           /* LTDC clock configuration */
void ltdc_layer_window_config(uint8_t layerx, uint16_t sx, uint16_t sy, uint16_t width, uint16_t height);       /* LTDC layer window config */
void ltdc_layer_parameter_config(uint8_t layerx, uint32_t bufaddr, uint8_t pixformat, uint8_t alpha, uint8_t alpha0, uint8_t bfac1, uint8_t bfac2, uint32_t bkcolor); /* LTDC layer parameter config */
uint16_t ltdc_panelid_read(void);                                                                               /* Read LTDC panel ID */
void ltdc_init(void);                                                                                           /* LTDC initialization */

#endif
