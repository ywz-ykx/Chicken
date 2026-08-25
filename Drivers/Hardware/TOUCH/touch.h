/**
 * @file        touch.h
 * @version     V1.0
 * @brief       Touch screen driver
 * @note        Supports resistive and capacitive touch screens
 */

#ifndef __TOUCH_H
#define __TOUCH_H

#include "./SYSTEM/sys/sys.h"
#include "./Hardware/TOUCH/gt9xxx.h"
#include "./Hardware/TOUCH/ft5206.h"


/******************************************************************************************/
/* Touch controller pin definitions: T_PEN/T_CS/T_MISO/T_MOSI/T_SCK */

#define T_PEN_GPIO_PORT                 GPIOH
#define T_PEN_GPIO_PIN                  GPIO_PIN_7
#define T_PEN_GPIO_CLK_ENABLE()         do{ __HAL_RCC_GPIOH_CLK_ENABLE(); }while(0)

#define T_CS_GPIO_PORT                  GPIOB
#define T_CS_GPIO_PIN                   GPIO_PIN_12
#define T_CS_GPIO_CLK_ENABLE()          do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)

#define T_MISO_GPIO_PORT                GPIOB
#define T_MISO_GPIO_PIN                 GPIO_PIN_13
#define T_MISO_GPIO_CLK_ENABLE()        do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)

#define T_MOSI_GPIO_PORT                GPIOD
#define T_MOSI_GPIO_PIN                 GPIO_PIN_13
#define T_MOSI_GPIO_CLK_ENABLE()        do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)

#define T_CLK_GPIO_PORT                 GPIOD
#define T_CLK_GPIO_PIN                  GPIO_PIN_12
#define T_CLK_GPIO_CLK_ENABLE()         do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)

/******************************************************************************************/

/* Resistive touch controller IO macros */
#define T_PEN           HAL_GPIO_ReadPin(T_PEN_GPIO_PORT, T_PEN_GPIO_PIN)             /* T_PEN */
#define T_MISO          HAL_GPIO_ReadPin(T_MISO_GPIO_PORT, T_MISO_GPIO_PIN)           /* T_MISO */

#define T_MOSI(x)       do{ x ? \
                            HAL_GPIO_WritePin(T_MOSI_GPIO_PORT, T_MOSI_GPIO_PIN, GPIO_PIN_SET) : \
                            HAL_GPIO_WritePin(T_MOSI_GPIO_PORT, T_MOSI_GPIO_PIN, GPIO_PIN_RESET); \
                        }while(0)                                                     /* T_MOSI */

#define T_CLK(x)        do{ x ? \
                            HAL_GPIO_WritePin(T_CLK_GPIO_PORT, T_CLK_GPIO_PIN, GPIO_PIN_SET) : \
                            HAL_GPIO_WritePin(T_CLK_GPIO_PORT, T_CLK_GPIO_PIN, GPIO_PIN_RESET); \
                        }while(0)                                                     /* T_CLK */

#define T_CS(x)         do{ x ? \
                            HAL_GPIO_WritePin(T_CS_GPIO_PORT, T_CS_GPIO_PIN, GPIO_PIN_SET) : \
                            HAL_GPIO_WritePin(T_CS_GPIO_PORT, T_CS_GPIO_PIN, GPIO_PIN_RESET); \
                        }while(0)                                                     /* T_CS */


#define TP_PRES_DOWN    0x8000      /* Touch pressed */
#define TP_CATH_PRES    0x4000      /* Touch detected (with press) */
#define CT_MAX_TOUCH    10          /* Max touch points supported */

/* Touch screen device structure */
typedef struct
{
    uint8_t (*init)(void);      /* Initialize touch controller */
    uint8_t (*scan)(uint8_t);   /* Scan touch screen: 0=screen scan, 1=coordinate scan */
    void (*adjust)(void);       /* Touch screen calibration */
    uint16_t x[CT_MAX_TOUCH];   /* Current coordinates */
    uint16_t y[CT_MAX_TOUCH];   /* Max 10 touch points; x[0],y[0]: current scan result;
                                 * x[9],y[9]: first press coordinates
                                 */

    uint16_t sta;               /* Touch status
                                 * b15: pressed(1)/released(0);
                                 * b14: 0=no touch detected; 1=touch detected;
                                 * b13~b10: reserved
                                 * b9~b0: points currently pressed (0=not pressed, 1=pressed)
                                 */

    /* Calibration parameters (5-point calibration, resistive touch only) */
    float xfac;                 /* X-axis scaling factor */
    float yfac;                 /* Y-axis scaling factor */
    short xc;                   /* Center X coordinate (ADC value) */
    short yc;                   /* Center Y coordinate (ADC value) */

    /* Touch screen type parameters (for axis swapping on full-touch panels)
     * b0: 0=vertical (X horizontal, Y vertical)
     *     1=horizontal (Y horizontal, X vertical)
     * b1~6: reserved
     * b7: 0=resistive; 1=capacitive
     */
    uint8_t touchtype;
} _m_tp_dev;

extern _m_tp_dev tp_dev;        /* Touch screen controller defined in touch.c */

/******************************************************************************************/

/* Touch screen functions */
uint8_t tp_init(void);                                                      /* Touch screen init */
uint8_t tp_scan(uint8_t mode);                                              /* Touch scan */
void tp_adjust(void);                                                       /* Touch calibration */
void tp_save_adjust_data(void);                                             /* Save calibration data */
uint8_t tp_get_adjust_data(void);                                           /* Load calibration data */
void tp_draw_big_point(uint16_t x, uint16_t y, uint32_t color);             /* Draw large point */

#endif
