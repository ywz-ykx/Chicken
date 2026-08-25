/**
 * @file        touch.c
 * @version     V1.0
 * @brief       Touch screen driver
 * @note        Supports resistive and capacitive touch screens
 */

#include "stdio.h"
#include "stdlib.h"
#include "./Hardware/LCD/lcd.h"
#include "./Hardware/TOUCH/touch.h"
#include "./SYSTEM/delay/delay.h"


_m_tp_dev tp_dev =
{
    tp_init,
    tp_scan,
    tp_adjust,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
};

/**
 * @brief       SPI write one byte to touch controller IC
 * @param       data: Byte to write
 * @retval      None
 */
static void tp_write_byte(uint8_t data)
{
    uint8_t count = 0;

    for (count = 0; count < 8; count++)
    {
        if (data & 0x80)    /* Send 1 */
        {
            T_MOSI(1);
        }
        else                /* Send 0 */
        {
            T_MOSI(0);
        }

        data <<= 1;
        T_CLK(0);
        delay_us(1);
        T_CLK(1);           /* Rising edge valid */
        delay_us(1);
    }
}

/**
 * @brief       SPI read ADC value from touch controller IC
 * @param       cmd: Command byte
 * @retval      ADC value (12-bit)
 */
static uint16_t tp_read_ad(uint8_t cmd)
{
    uint8_t count = 0;
    uint16_t num = 0;

    T_CLK(0);           /* Set clock low first */
    T_MOSI(0);          /* Set data low */
    T_CS(0);            /* Chip select the touch IC */
    tp_write_byte(cmd); /* Send command */
    delay_us(6);        /* ADS7846 max conversion time: 6us */
    T_CLK(0);
    delay_us(1);
    T_CLK(1);           /* First clock: clear BUSY */
    delay_us(1);
    T_CLK(0);

    for (count = 0; count < 16; count++)    /* Read 16 bits, only upper 12 valid */
    {
        num <<= 1;
        T_CLK(0);       /* Falling edge valid */
        delay_us(1);
        T_CLK(1);

        if (T_MISO)num++;
    }

    num >>= 4;          /* Only upper 12 bits valid */
    T_CS(1);            /* Release chip select */
    return num;
}

/* Resistive touch data acquisition and filtering parameters */
#define TP_READ_TIMES   5       /* Read count */
#define TP_LOST_VAL     1       /* Discard value count */

/**
 * @brief       Read one filtered coordinate value (X or Y)
 * @note        Reads TP_READ_TIMES samples, sorts them, discards the upper
 *              and lower TP_LOST_VAL values, then averages the middle values.
 *              Requires: TP_READ_TIMES > 2*TP_LOST_VAL.
 *
 * @param       cmd: Command
 *   @arg       0XD0: Read X coordinate (vertical screen, Y swapped pairs)
 *   @arg       0X90: Read Y coordinate (vertical screen, X swapped pairs)
 *
 * @retval      Filtered ADC value (12-bit)
 */
static uint16_t tp_read_xoy(uint8_t cmd)
{
    uint16_t i, j;
    uint16_t buf[TP_READ_TIMES];
    uint16_t sum = 0;
    uint16_t temp;

    for (i = 0; i < TP_READ_TIMES; i++)      /* Read TP_READ_TIMES samples */
    {
        buf[i] = tp_read_ad(cmd);
    }

    for (i = 0; i < TP_READ_TIMES - 1; i++)  /* Bubble sort ascending */
    {
        for (j = i + 1; j < TP_READ_TIMES; j++)
        {
            if (buf[i] > buf[j])
            {
                temp = buf[i];
                buf[i] = buf[j];
                buf[j] = temp;
            }
        }
    }

    sum = 0;

    for (i = TP_LOST_VAL; i < TP_READ_TIMES - TP_LOST_VAL; i++)   /* Discard extremes */
    {
        sum += buf[i];  /* Sum remaining values */
    }

    temp = sum / (TP_READ_TIMES - 2 * TP_LOST_VAL); /* Average */
    return temp;
}

/**
 * @brief       Read X and Y coordinate values
 * @param       x: Pointer to X coordinate (out)
 * @param       y: Pointer to Y coordinate (out)
 * @retval      None
 */
static void tp_read_xy(uint16_t *x, uint16_t *y)
{
    uint16_t xval, yval;

    if (tp_dev.touchtype & 0X01)    /* X/Y axes swapped relative to screen */
    {
        xval = tp_read_xoy(0X90);   /* Read X-axis AD value, with direction transform */
        yval = tp_read_xoy(0XD0);   /* Read Y-axis AD value */
    }
    else                            /* X/Y axes match screen orientation */
    {
        xval = tp_read_xoy(0XD0);   /* Read X-axis AD value */
        yval = tp_read_xoy(0X90);   /* Read Y-axis AD value */
    }

    *x = xval;
    *y = yval;
}

/* Maximum deviation between two consecutive X,Y readings */
#define TP_ERR_RANGE    50

/**
 * @brief       Dual-read with enhanced filtering
 * @note        Reads the touch IC twice; if the deviation between two readings
 *              is within ERR_RANGE, the average is accepted as valid.
 *              This function significantly improves accuracy.
 *
 * @param       x: Pointer to X coordinate (out)
 * @param       y: Pointer to Y coordinate (out)
 * @retval      0: failed; 1: success
 */
static uint8_t tp_read_xy2(uint16_t *x, uint16_t *y)
{
    uint16_t x1, y1;
    uint16_t x2, y2;

    tp_read_xy(&x1, &y1);   /* First reading */
    tp_read_xy(&x2, &y2);   /* Second reading */

    /* Both readings within +/-TP_ERR_RANGE */
    if (((x2 <= x1 && x1 < x2 + TP_ERR_RANGE) || (x1 <= x2 && x2 < x1 + TP_ERR_RANGE)) &&
            ((y2 <= y1 && y1 < y2 + TP_ERR_RANGE) || (y1 <= y2 && y2 < y1 + TP_ERR_RANGE)))
    {
        *x = (x1 + x2) / 2;
        *y = (y1 + y2) / 2;
        return 1;
    }

    return 0;
}

/******************************************************************************************/
/* LCD-related functions for calibration */

/**
 * @brief       Draw a calibration crosshair point
 * @param       x, y: Center coordinate
 * @param       color: Color
 * @retval      None
 */
static void tp_draw_touch_point(uint16_t x, uint16_t y, uint32_t color)
{
    lcd_draw_line(x - 12, y, x + 13, y, color); /* Horizontal line */
    lcd_draw_line(x, y - 12, x, y + 13, color); /* Vertical line */
    lcd_draw_point(x + 1, y + 1, color);
    lcd_draw_point(x - 1, y + 1, color);
    lcd_draw_point(x + 1, y - 1, color);
    lcd_draw_point(x - 1, y - 1, color);
    lcd_draw_circle(x, y, 6, color);            /* Draw outer circle */
}

/**
 * @brief       Draw a large point (2x2 pixels)
 * @param       x, y: Top-left coordinate
 * @param       color: Color
 * @retval      None
 */
void tp_draw_big_point(uint16_t x, uint16_t y, uint32_t color)
{
    lcd_draw_point(x, y, color);       /* Center dot */
    lcd_draw_point(x + 1, y, color);
    lcd_draw_point(x, y + 1, color);
    lcd_draw_point(x + 1, y + 1, color);
}

/******************************************************************************************/

/**
 * @brief       Touch screen scan function
 * @param       mode: Scan mode
 *   @arg       0: Screen coordinate scan
 *   @arg       1: Raw coordinate scan (for calibration)
 *
 * @retval      0: No touch detected; 1: Touch detected
 */
uint8_t tp_scan(uint8_t mode)
{
    if (T_PEN == 0)     /* Touch press detected */
    {
        if (mode)       /* Raw coordinate read, no transform */
        {
            tp_read_xy2(&tp_dev.x[0], &tp_dev.y[0]);
        }
        else if (tp_read_xy2(&tp_dev.x[0], &tp_dev.y[0]))     /* Screen coordinate read with transform */
        {
            /* Convert physical X coordinate to logical (LCD) coordinate */
            tp_dev.x[0] = (signed short)(tp_dev.x[0] - tp_dev.xc) / tp_dev.xfac + lcddev.width / 2;

            /* Convert physical Y coordinate to logical (LCD) coordinate */
            tp_dev.y[0] = (signed short)(tp_dev.y[0] - tp_dev.yc) / tp_dev.yfac + lcddev.height / 2;
        }

        if ((tp_dev.sta & TP_PRES_DOWN) == 0)   /* Not previously pressed */
        {
            tp_dev.sta = TP_PRES_DOWN | TP_CATH_PRES;   /* Mark as pressed */
            tp_dev.x[CT_MAX_TOUCH - 1] = tp_dev.x[0];   /* Record first press coordinate */
            tp_dev.y[CT_MAX_TOUCH - 1] = tp_dev.y[0];
        }
    }
    else
    {
        if (tp_dev.sta & TP_PRES_DOWN)      /* Previously pressed */
        {
            tp_dev.sta &= ~TP_PRES_DOWN;    /* Mark as released */
        }
        else     /* Not pressed previously */
        {
            tp_dev.x[CT_MAX_TOUCH - 1] = 0;
            tp_dev.y[CT_MAX_TOUCH - 1] = 0;
            tp_dev.x[0] = 0xffff;
            tp_dev.y[0] = 0xffff;
        }
    }

    return tp_dev.sta & TP_PRES_DOWN; /* Return current touch state */
}

/* TP_SAVE_ADDR_BASE: EEPROM base address for calibration data storage.
 * Occupies 13 bytes.
 */
#define TP_SAVE_ADDR_BASE   40

/**
 * @brief       Save touch calibration data
 * @note        Calibration parameters (xfac, yfac, xc, yc, touchtype flag) are
 *              stored in the tp_dev structure. EEPROM save is disabled (no 24C16).
 * @param       None
 * @retval      None
 */
void tp_save_adjust_data(void)
{
    /* EEPROM save disabled (24cxx removed); calibration data lives in tp_dev RAM */
}

/**
 * @brief       Read touch calibration data from EEPROM
 * @note        Reads calibration parameters (xfac, yfac, xc, yc) plus validity marker.
 *              EEPROM read is disabled (no 24C16), defaults are used.
 * @param       None
 * @retval      0: read failed, calibration needed
 *              1: read success, already calibrated
 */
uint8_t tp_get_adjust_data(void)
{
    uint8_t temp = 0;

    /* EEPROM read disabled (24cxx removed). Defaults are set
     * at compile time in the tp_dev initializer.
     */
    temp = 0;   /* Mark as not calibrated */

    if (temp == 0X0A)   /* Valid calibration marker */
    {
        return 1;
    }

    return 0;
}

/* Calibration prompt string */
char *const TP_REMIND_MSG_TBL = "Please use the stylus click the cross on the screen.The cross will always move until the screen adjustment is completed.";

/**
 * @brief       Display calibration info (5-point values and scaling factors)
 * @param       xy[5][2]: 5 calibration point coordinate values
 * @param       px, py: X/Y scaling factors (closer to 1 = better)
 * @retval      None
 */
static void tp_adjust_info_show(uint16_t xy[5][2], double px, double py)
{
    uint8_t i;
    char sbuf[20];

    for (i = 0; i < 5; i++)   /* Display 5 calibration point coordinates */
    {
        sprintf(sbuf, "x%d:%d", i + 1, xy[i][0]);
        lcd_show_string(40, 160 + (i * 20), lcddev.width, lcddev.height, 16, sbuf, RED);
        sprintf(sbuf, "y%d:%d", i + 1, xy[i][1]);
        lcd_show_string(40 + 80, 160 + (i * 20), lcddev.width, lcddev.height, 16, sbuf, RED);
    }

    /* Display X/Y scaling factors */
    lcd_fill(40, 160 + (i * 20), lcddev.width - 1, 16, WHITE);  /* Clear previous px,py display */
    sprintf(sbuf, "px:%0.2f", px);
    sbuf[7] = 0; /* String terminator */
    lcd_show_string(40, 160 + (i * 20), lcddev.width, lcddev.height, 16, sbuf, RED);
    sprintf(sbuf, "py:%0.2f", py);
    sbuf[7] = 0; /* String terminator */
    lcd_show_string(40 + 80, 160 + (i * 20), lcddev.width, lcddev.height, 16, sbuf, RED);
}

/**
 * @brief       Touch screen calibration (5-point method)
 * @note        Uses 5-point calibration. Computes xfac/yfac scaling factors
 *              and xc/yc center coordinates (4 parameters total).
 *              Physical coordinate: ADC raw value, range 0~4095.
 *              Logical coordinate: LCD screen coordinate, range = LCD resolution.
 *
 * @param       None
 * @retval      None
 */
void tp_adjust(void)
{
    uint16_t pxy[5][2];     /* Calibration point buffer */
    uint8_t  cnt = 0;
    short s1, s2, s3, s4;   /* 4 intermediate values */
    double px, py;          /* X/Y axis scaling factors for validation */
    uint16_t outtime = 0;
    cnt = 0;

    lcd_clear(WHITE);       /* Clear screen */
    lcd_show_string(40, 40, 160, 100, 16, TP_REMIND_MSG_TBL, RED); /* Show prompt */
    tp_draw_touch_point(20, 20, RED);   /* Draw point 1 */
    tp_dev.sta = 0;         /* Clear touch signal */

    while (1)               /* Auto-exit if no press within 10s */
    {
        tp_dev.scan(1);     /* Scan raw coordinates */

        if ((tp_dev.sta & 0xc000) == TP_CATH_PRES)   /* Touch press detected (and released) */
        {
            outtime = 0;
            tp_dev.sta &= ~TP_CATH_PRES;    /* Clear touch press flag */

            pxy[cnt][0] = tp_dev.x[0];      /* Record X physical coordinate */
            pxy[cnt][1] = tp_dev.y[0];      /* Record Y physical coordinate */
            cnt++;

            switch (cnt)
            {
                case 1:
                    tp_draw_touch_point(20, 20, WHITE);                 /* Erase point 1 */
                    tp_draw_touch_point(lcddev.width - 20, 20, RED);    /* Draw point 2 */
                    break;

                case 2:
                    tp_draw_touch_point(lcddev.width - 20, 20, WHITE);  /* Erase point 2 */
                    tp_draw_touch_point(20, lcddev.height - 20, RED);   /* Draw point 3 */
                    break;

                case 3:
                    tp_draw_touch_point(20, lcddev.height - 20, WHITE); /* Erase point 3 */
                    tp_draw_touch_point(lcddev.width - 20, lcddev.height - 20, RED);  /* Draw point 4 */
                    break;

                case 4:
                    lcd_clear(WHITE);   /* Clear and draw center point */
                    tp_draw_touch_point(lcddev.width / 2, lcddev.height / 2, RED);    /* Draw point 5 */
                    break;

                case 5:     /* All 5 points collected */
                    s1 = pxy[1][0] - pxy[0][0]; /* Point 2 vs point 1 X difference (AD) */
                    s3 = pxy[3][0] - pxy[2][0]; /* Point 4 vs point 3 X difference (AD) */
                    s2 = pxy[3][1] - pxy[1][1]; /* Point 4 vs point 2 Y difference (AD) */
                    s4 = pxy[2][1] - pxy[0][1]; /* Point 3 vs point 1 Y difference (AD) */

                    px = (double)s1 / s3;       /* X-axis scaling factor */
                    py = (double)s2 / s4;       /* Y-axis scaling factor */

                    if (px < 0)px = -px;        /* Take absolute value */
                    if (py < 0)py = -py;        /* Take absolute value */

                    if (px < 0.95 || px > 1.05 || py < 0.95 || py > 1.05 ||     /* Scaling invalid */
                            abs(s1) > 4095 || abs(s2) > 4095 || abs(s3) > 4095 || abs(s4) > 4095 || /* Value out of range */
                            abs(s1) == 0 || abs(s2) == 0 || abs(s3) == 0 || abs(s4) == 0            /* Value zero */
                       )
                    {
                        cnt = 0;
                        tp_draw_touch_point(lcddev.width / 2, lcddev.height / 2, WHITE); /* Erase point 5 */
                        tp_draw_touch_point(20, 20, RED);   /* Redraw point 1 */
                        tp_adjust_info_show(pxy, px, py);   /* Show current info for debugging */
                        continue;
                    }

                    tp_dev.xfac = (float)(s1 + s3) / (2 * (lcddev.width - 40));
                    tp_dev.yfac = (float)(s2 + s4) / (2 * (lcddev.height - 40));

                    tp_dev.xc = pxy[4][0];      /* X center physical coordinate */
                    tp_dev.yc = pxy[4][1];      /* Y center physical coordinate */

                    lcd_clear(WHITE);   /* Clear screen */
                    lcd_show_string(35, 110, lcddev.width, lcddev.height, 16, "Touch Screen Adjust OK!", BLUE); /* Calibration done */
                    delay_ms(1000);
                    tp_save_adjust_data();

                    lcd_clear(WHITE);   /* Clear screen */
                    return;             /* Calibration complete */
            }
        }

        delay_ms(10);
        outtime++;

        if (outtime > 1000)
        {
            tp_get_adjust_data();
            break;
        }
    }
}

/**
 * @brief       Touch screen initialization
 * @param       None
 * @retval      0: no calibration needed
 *              1: calibrated (calibration performed previously)
 */
uint8_t tp_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;

    tp_dev.touchtype = 0;                   /* Default: resistive & vertical */
    tp_dev.touchtype |= lcddev.dir & 0X01;  /* Adjust based on LCD orientation */

    if (gt9xxx_init() == 0)                 /* If GT-series IC detected, use GT9xxx driver */
    {
        tp_dev.scan = gt9xxx_scan;          /* Set scan function to GT9xxx */
        tp_dev.touchtype |= 0X80;           /* Capacitive touch */
        return 0;
    }
    else if(ft5206_init() == 0)             /* If FT-series IC detected, use FT5206 driver */
    {
        tp_dev.scan = ft5206_scan;          /* Set scan function to FT5206 */
        tp_dev.touchtype |= 0X80;           /* Capacitive touch */
        return 0;
    }

    /* Resistive touch screen initialization */
    T_PEN_GPIO_CLK_ENABLE();    /* T_PEN pin clock enable */
    T_CS_GPIO_CLK_ENABLE();     /* T_CS pin clock enable */
    T_MISO_GPIO_CLK_ENABLE();   /* T_MISO pin clock enable */
    T_MOSI_GPIO_CLK_ENABLE();   /* T_MOSI pin clock enable */
    T_CLK_GPIO_CLK_ENABLE();    /* T_CLK pin clock enable */

    gpio_init_struct.Pin = T_PEN_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_INPUT;                 /* Input */
    gpio_init_struct.Pull = GPIO_PULLUP;                     /* Pull-up */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_MEDIUM;         /* Speed */
    HAL_GPIO_Init(T_PEN_GPIO_PORT, &gpio_init_struct);       /* Init T_PEN pin */

    gpio_init_struct.Pin = T_MISO_GPIO_PIN;
    HAL_GPIO_Init(T_MISO_GPIO_PORT, &gpio_init_struct);      /* Init T_MISO pin */

    gpio_init_struct.Pin = T_MOSI_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;             /* Push-pull output */
    gpio_init_struct.Pull = GPIO_PULLUP;                     /* Pull-up */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_MEDIUM;         /* Speed */
    HAL_GPIO_Init(T_MOSI_GPIO_PORT, &gpio_init_struct);      /* Init T_MOSI pin */

    gpio_init_struct.Pin = T_CLK_GPIO_PIN;
    HAL_GPIO_Init(T_CLK_GPIO_PORT, &gpio_init_struct);       /* Init T_CLK pin */

    gpio_init_struct.Pin = T_CS_GPIO_PIN;
    HAL_GPIO_Init(T_CS_GPIO_PORT, &gpio_init_struct);        /* Init T_CS pin */

    tp_read_xy(&tp_dev.x[0], &tp_dev.y[0]);                  /* Initial read */
    /* 24cxx EEPROM removed, touch uses default calibration */

    if (tp_get_adjust_data())
    {
        return 0;                                            /* Already calibrated */
    }
    else                                                     /* Not calibrated */
    {
        lcd_clear(WHITE);                                    /* Clear screen */
        tp_adjust();                                         /* Run calibration */
        tp_save_adjust_data();
    }

    tp_get_adjust_data();

    return 1;
}
