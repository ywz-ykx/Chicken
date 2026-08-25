/**
 * @file        gt9xxx.h
 * @version     V1.0
 * @brief       电容触摸控制器 - GT9xxx 系列驱动头文件
 * @note        支持 GT9147 / GT917S / GT967 / GT968 / GT1151 / GT9271 等型号
 */

#ifndef __GT9XXX_H
#define __GT9XXX_H

#include "./SYSTEM/sys/sys.h"


/******************************************************************************************/
/* GT9XXX INT 和 RST 引脚定义 */

#define GT9XXX_RST_GPIO_PORT            GPIOB
#define GT9XXX_RST_GPIO_PIN             GPIO_PIN_12
#define GT9XXX_RST_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)   /* PB 口时钟使能 */

#define GT9XXX_INT_GPIO_PORT            GPIOH
#define GT9XXX_INT_GPIO_PIN             GPIO_PIN_7
#define GT9XXX_INT_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOH_CLK_ENABLE(); }while(0)   /* PH 口时钟使能 */

/******************************************************************************************/

/* IO 操作宏 (直接连接 MCU, 未经 I2C IO 扩展) */
#define GT9XXX_RST(x)     do{ x ? \
                              HAL_GPIO_WritePin(GT9XXX_RST_GPIO_PORT, GT9XXX_RST_GPIO_PIN, GPIO_PIN_SET) : \
                              HAL_GPIO_WritePin(GT9XXX_RST_GPIO_PORT, GT9XXX_RST_GPIO_PIN, GPIO_PIN_RESET); \
                          }while(0)                                                       /* 复位引脚 */

#define GT9XXX_INT        HAL_GPIO_ReadPin(GT9XXX_INT_GPIO_PORT, GT9XXX_INT_GPIO_PIN)     /* 中断引脚 */


/* I2C 读写命令 */
#define GT9XXX_CMD_WR       0X28        /* 写命令 */
#define GT9XXX_CMD_RD       0X29        /* 读命令 */

/* GT9XXX 寄存器定义 */
#define GT9XXX_CTRL_REG     0X8040      /* 控制寄存器 */
#define GT9XXX_CFGS_REG     0X8047      /* 配置起始地址寄存器 */
#define GT9XXX_CHECK_REG    0X80FF      /* 校验和寄存器 */
#define GT9XXX_PID_REG      0X8140      /* 产品 ID 寄存器 */

#define GT9XXX_GSTID_REG    0X814E      /* 当前检测到的触摸点数 */
#define GT9XXX_TP1_REG      0X8150      /* 第1个触摸点数据地址 */
#define GT9XXX_TP2_REG      0X8158      /* 第2个触摸点数据地址 */
#define GT9XXX_TP3_REG      0X8160      /* 第3个触摸点数据地址 */
#define GT9XXX_TP4_REG      0X8168      /* 第4个触摸点数据地址 */
#define GT9XXX_TP5_REG      0X8170      /* 第5个触摸点数据地址 */
#define GT9XXX_TP6_REG      0X8178      /* 第6个触摸点数据地址 */
#define GT9XXX_TP7_REG      0X8180      /* 第7个触摸点数据地址 */
#define GT9XXX_TP8_REG      0X8188      /* 第8个触摸点数据地址 */
#define GT9XXX_TP9_REG      0X8190      /* 第9个触摸点数据地址 */
#define GT9XXX_TP10_REG     0X8198      /* 第10个触摸点数据地址 */

/******************************************************************************************/

uint8_t gt9xxx_wr_reg(uint16_t reg, uint8_t *buf, uint8_t len);   /* 写 GT9xxx 寄存器 */
void gt9xxx_rd_reg(uint16_t reg, uint8_t *buf, uint8_t len);      /* 读 GT9xxx 寄存器 */
uint8_t gt9xxx_init(void);                                        /* 初始化 GT9xxx */
uint8_t gt9xxx_scan(uint8_t mode);                                /* GT9xxx 触摸扫描 */

#endif
