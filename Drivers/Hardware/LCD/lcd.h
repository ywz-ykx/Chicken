/**
 * @file        lcd.h
 * @version     V1.0
 * @brief       LCD display application functions
 */

#ifndef __LCD_H
#define __LCD_H

#include "stdlib.h"
#include "./SYSTEM/sys/sys.h"
#include "./Hardware/LCD/ltdc.h"


/******************************************************************************************/
/* LCD PWREN pin definition
 * LCD_PWREN controls the LCD_5V power switch; set to 1 to enable
 */

#define LCD_PWREN_GPIO_PORT               GPIOC
#define LCD_PWREN_GPIO_PIN                GPIO_PIN_1
#define LCD_PWREN_GPIO_CLK_ENABLE()       do{ __HAL_RCC_GPIOC_CLK_ENABLE(); }while(0)   /* PCx clock enable */

/* LCD power control macro */
#define LCD_PWREN(x)      do{ x ? \
                              HAL_GPIO_WritePin(LCD_PWREN_GPIO_PORT, LCD_PWREN_GPIO_PIN, GPIO_PIN_SET) : \
                              HAL_GPIO_WritePin(LCD_PWREN_GPIO_PORT, LCD_PWREN_GPIO_PIN, GPIO_PIN_RESET); \
                          }while(0)

/******************************************************************************************/

/* LCD key parameters */
typedef struct
{
    uint16_t width;     /* LCD width */
    uint16_t height;    /* LCD height */
    uint16_t id;        /* LCD ID */
    uint8_t dir;        /* 0: vertical; 1: horizontal */
} _lcd_dev;

/* LCD globals */
extern _lcd_dev lcddev; /* LCD key parameters */

/* LCD drawing colors */
extern uint32_t  g_point_color;     /* Pen color, default: red */
extern uint32_t  g_back_color;      /* Background color, default: white */

/* LCD backlight macro */
#define LCD_BL(x)      do{ x ? \
                           HAL_GPIO_WritePin(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN, GPIO_PIN_SET) : \
                           HAL_GPIO_WritePin(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN, GPIO_PIN_RESET); \
                       }while(0)

/* LCD reset macro */
#define LCD_RST(x)     do{ x ? \
                           HAL_GPIO_WritePin(LTDC_RST_GPIO_PORT, LTDC_RST_GPIO_PIN, GPIO_PIN_SET) : \
                           HAL_GPIO_WritePin(LTDC_RST_GPIO_PORT, LTDC_RST_GPIO_PIN, GPIO_PIN_RESET); \
                       }while(0)

/******************************************************************************************/
/* LCD color definitions */

#if LTDC_PIXFORMAT == LTDC_PIXFORMAT_RGB565

/* Basic colors */
#define WHITE           0xFFFF          /* White */
#define BLACK           0x0000          /* Black */
#define RED             0xF800          /* Red */
#define GREEN           0x07E0          /* Green */
#define BLUE            0x001F          /* Blue */
#define MAGENTA         0XF81F          /* Magenta = BLUE + RED */
#define YELLOW          0XFFE0          /* Yellow = GREEN + RED */
#define CYAN            0X07FF          /* Cyan = GREEN + BLUE */

/* Extended colors */
#define BROWN           0XBC40          /* Brown */
#define BRRED           0XFC07          /* Brick red */
#define GRAY            0X8430          /* Gray */
#define DARKBLUE        0X01CF          /* Dark blue */
#define LIGHTBLUE       0X7D7C          /* Light blue */
#define GRAYBLUE        0X5458          /* Gray blue */
#define LIGHTGREEN      0X841F          /* Light green */
#define LGRAY           0XC618          /* Light gray (PANNEL), panel background */
#define LGRAYBLUE       0XA651          /* Light gray-blue (intermediate background) */
#define LBBLUE          0X2B12          /* Light blue (selected item background) */

#elif LTDC_PIXFORMAT == LTDC_PIXFORMAT_RGB888

#define WHITE           0xFFFFFF
#define BLACK           0x000000
#define RED             0xFF0000
#define GREEN           0x00FF00
#define BLUE            0x0000FF
#define MAGENTA         0XFF00FF
#define YELLOW          0XFFFF00
#define CYAN            0X00FFFF
#define BROWN           0xB88800
#define BRRED           0XF88038
#define GRAY            0X808480
#define DARKBLUE        0X003878
#define LIGHTBLUE       0X78ACE0
#define GRAYBLUE        0X5088C0
#define LIGHTGREEN      0X8080F8
#define LGRAY           0XC0C0C0
#define LGRAYBLUE       0XA0C888
#define LBBLUE          0x286090

#elif LTDC_PIXFORMAT == LTDC_PIXFORMAT_ARGB8888

#define WHITE           0xFFFFFFFF
#define BLACK           0xFF000000
#define RED             0xFFFF0000
#define GREEN           0xFF00FF00
#define BLUE            0xFF0000FF
#define MAGENTA         0XFFFF00FF
#define YELLOW          0XFFFFFF00
#define CYAN            0xFF00FFFF
#define BROWN           0xFFB88800
#define BRRED           0XFFF88038
#define GRAY            0XFF808480
#define DARKBLUE        0XFF003878
#define LIGHTBLUE       0XFF78ACE0
#define GRAYBLUE        0XFF5088C0
#define LIGHTGREEN      0XFF8080F8
#define LGRAY           0XFFC0C0C0
#define LGRAYBLUE       0XFFA0C888
#define LBBLUE          0xFF286090

#endif

/******************************************************************************************/
/* Function declarations */

void lcd_init(void);                        /* Initialize LCD */
void lcd_display_on(void);                  /* Display on */
void lcd_display_off(void);                 /* Display off */
void lcd_scan_dir(uint8_t dir);             /* Set screen scan direction */
void lcd_display_dir(uint8_t dir);          /* Set screen display orientation */

void lcd_write_ram_prepare(void);                              /* Prepare to write GRAM */
void lcd_set_cursor(uint16_t x, uint16_t y);                   /* Set cursor position */
uint32_t lcd_rgb565torgb888(uint16_t rgb565);                  /* Convert RGB565 to RGB888 */
uint32_t lcd_read_point(uint16_t x, uint16_t y);               /* Read pixel */
void lcd_draw_point(uint16_t x, uint16_t y, uint32_t color);   /* Draw pixel */

void lcd_clear(uint32_t color);                                                                /* Clear screen */
void lcd_fill_circle(uint16_t x, uint16_t y, uint16_t r, uint32_t color);                      /* Draw filled circle */
void lcd_draw_circle(uint16_t x0, uint16_t y0, uint8_t r, uint32_t color);                     /* Draw circle */
void lcd_draw_hline(uint16_t x, uint16_t y, uint16_t len, uint32_t color);                     /* Draw horizontal line */
void lcd_set_window(uint16_t sx, uint16_t sy, uint16_t width, uint16_t height);                /* Set drawing window */
void lcd_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color);             /* Solid color fill */
void lcd_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color);      /* Multi-color fill */
void lcd_draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint32_t color);        /* Draw line */
void lcd_draw_rectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint32_t color);   /* Draw rectangle */

void lcd_show_char(uint16_t x, uint16_t y, char chr, uint8_t size, uint8_t mode, uint32_t color);                       /* Display single character */
void lcd_show_num(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint32_t color);                     /* Display number */
void lcd_show_xnum(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint8_t mode, uint32_t color);      /* Display number (extended) */
void lcd_show_string(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t size, char *p, uint32_t color);   /* Display string */

#endif
