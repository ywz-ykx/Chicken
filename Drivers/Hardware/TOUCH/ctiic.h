/**
 * @file        ctiic.h
 * @version     V1.0
 * @brief       电容触摸控制器 - I2C 通信层头文件
 */

#ifndef __CTIIC_H
#define __CTIIC_H

#include "./SYSTEM/sys/sys.h"


/******************************************************************************************/
/* CT_IIC 引脚定义 */

#define CT_IIC_SCL_GPIO_PORT            GPIOD
#define CT_IIC_SCL_GPIO_PIN             GPIO_PIN_12
#define CT_IIC_SCL_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)   /* PD 口时钟使能 */

#define CT_IIC_SDA_GPIO_PORT            GPIOD
#define CT_IIC_SDA_GPIO_PIN             GPIO_PIN_13
#define CT_IIC_SDA_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)   /* PD 口时钟使能 */

/******************************************************************************************/

/* IO 操作宏 */
#define CT_IIC_SCL(x)      do{ x ? \
                               HAL_GPIO_WritePin(CT_IIC_SCL_GPIO_PORT, CT_IIC_SCL_GPIO_PIN, GPIO_PIN_SET) : \
                               HAL_GPIO_WritePin(CT_IIC_SCL_GPIO_PORT, CT_IIC_SCL_GPIO_PIN, GPIO_PIN_RESET); \
                           }while(0)       /* SCL */

#define CT_IIC_SDA(x)      do{ x ? \
                               HAL_GPIO_WritePin(CT_IIC_SDA_GPIO_PORT, CT_IIC_SDA_GPIO_PIN, GPIO_PIN_SET) : \
                               HAL_GPIO_WritePin(CT_IIC_SDA_GPIO_PORT, CT_IIC_SDA_GPIO_PIN, GPIO_PIN_RESET); \
                           }while(0)       /* SDA */

#define CT_READ_SDA        HAL_GPIO_ReadPin(CT_IIC_SDA_GPIO_PORT, CT_IIC_SDA_GPIO_PIN) /* 读取 SDA */

/******************************************************************************************/

/* I2C 总线操作函数 */
void ct_iic_init(void);                      /* 初始化 I2C IO */
void ct_iic_start(void);                     /* 发送 I2C 起始信号 */
void ct_iic_stop(void);                      /* 发送 I2C 停止信号 */
void ct_iic_ack(void);                       /* 发送 ACK */
void ct_iic_nack(void);                      /* 发送 NACK */
uint8_t ct_iic_wait_ack(void);               /* 等待 ACK */
void ct_iic_send_byte(uint8_t txd);          /* 发送一个字节 */
uint8_t ct_iic_read_byte(uint8_t ack);       /* 读取一个字节 */

#endif
