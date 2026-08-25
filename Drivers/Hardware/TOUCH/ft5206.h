/**
 * @file        ft5206.h
 * @version     V1.0
 * @brief       电容触摸控制器 - FT5206/FT5426 驱动头文件
 */

#ifndef __FT5206_H
#define __FT5206_H

#include "./SYSTEM/sys/sys.h"


/******************************************************************************************/
/* FT5206 INT 和 RST 引脚定义 */

#define FT5206_RST_GPIO_PORT            GPIOB
#define FT5206_RST_GPIO_PIN             GPIO_PIN_12
#define FT5206_RST_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)   /* PB 口时钟使能 */

#define FT5206_INT_GPIO_PORT            GPIOH
#define FT5206_INT_GPIO_PIN             GPIO_PIN_7
#define FT5206_INT_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOH_CLK_ENABLE(); }while(0)   /* PH 口时钟使能 */

/******************************************************************************************/

/* IO 操作宏 (直接连接 MCU, 未经 I2C IO 扩展) */
#define FT5206_RST(x)       do{ x ? \
                                HAL_GPIO_WritePin(FT5206_RST_GPIO_PORT, FT5206_RST_GPIO_PIN, GPIO_PIN_SET) : \
                                HAL_GPIO_WritePin(FT5206_RST_GPIO_PORT, FT5206_RST_GPIO_PIN, GPIO_PIN_RESET); \
                            }while(0)                                                   /* FT5206 复位引脚 */

#define FT5206_INT          HAL_GPIO_ReadPin(FT5206_INT_GPIO_PORT, FT5206_INT_GPIO_PIN) /* 读取 FT5206 中断引脚 */

/* I2C 读写命令 */
#define FT5206_CMD_WR               0X70        /* 写命令 (最低位为 0) */
#define FT5206_CMD_RD               0X71        /* 读命令 (最低位为 1) */

/* FT5206 寄存器定义 */
#define FT5206_DEVIDE_MODE          0x00        /* 模式控制寄存器 */
#define FT5206_REG_NUM_FINGER       0x02        /* 触摸状态寄存器 */

#define FT5206_TP1_REG              0X03        /* 第1个触摸点数据地址 */
#define FT5206_TP2_REG              0X09        /* 第2个触摸点数据地址 */
#define FT5206_TP3_REG              0X0F        /* 第3个触摸点数据地址 */
#define FT5206_TP4_REG              0X15        /* 第4个触摸点数据地址 */
#define FT5206_TP5_REG              0X1B        /* 第5个触摸点数据地址 */

#define FT5206_ID_G_LIB_VERSION     0xA1        /* 版本号 */
#define FT5206_ID_G_MODE            0xA4        /* 中断模式控制寄存器 */
#define FT5206_ID_G_THGROUP         0x80        /* 触摸有效值设置寄存器 */
#define FT5206_ID_G_PERIODACTIVE    0x88        /* 激活状态周期设置寄存器 */

/******************************************************************************************/

uint8_t ft5206_wr_reg(uint16_t reg, uint8_t *buf, uint8_t len);  /* 写 FT5206 寄存器 */
void ft5206_rd_reg(uint16_t reg, uint8_t *buf, uint8_t len);     /* 读 FT5206 寄存器 */
uint8_t ft5206_init(void);                                       /* 初始化 FT5206 */
uint8_t ft5206_scan(uint8_t mode);                               /* FT5206 触摸扫描 */

#endif
