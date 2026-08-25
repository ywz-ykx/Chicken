/**
 * @file        ctiic.c
 * @version     V1.0
 * @brief       电容触摸控制器 - I2C 通信层
 */

#include "./Hardware/TOUCH/ctiic.h"
#include "./SYSTEM/delay/delay.h"


/**
 * @brief       I2C 速度延时
 * @param       无
 * @retval      无
 */
static void ct_iic_delay(void)
{
    delay_us(2);
}

/**
 * @brief       触摸控制芯片 I2C 接口初始化
 * @param       无
 * @retval      无
 */
void ct_iic_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;

    CT_IIC_SCL_GPIO_CLK_ENABLE();                            /* SCL 引脚时钟使能 */
    CT_IIC_SDA_GPIO_CLK_ENABLE();                            /* SDA 引脚时钟使能 */

    gpio_init_struct.Pin = CT_IIC_SCL_GPIO_PIN;              /* SCL 引脚 */
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;             /* 推挽输出 */
    gpio_init_struct.Pull = GPIO_PULLUP;                     /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_MEDIUM;         /* 中速 */
    HAL_GPIO_Init(CT_IIC_SCL_GPIO_PORT, &gpio_init_struct);  /* 初始化 SCL */

    gpio_init_struct.Pin = CT_IIC_SDA_GPIO_PIN;              /* SDA 引脚 */
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_OD;             /* 开漏输出 */
    HAL_GPIO_Init(CT_IIC_SDA_GPIO_PORT, &gpio_init_struct);  /* 初始化 SDA */
    /* SDA 引脚模式: 开漏输出, 既能输出低电平, 也能读取外部信号电平 */

    ct_iic_stop();                                           /* 发送停止信号, 复位设备 */
}

/**
 * @brief       产生 I2C 起始信号
 * @param       无
 * @retval      无
 */
void ct_iic_start(void)
{
    CT_IIC_SDA(1);
    CT_IIC_SCL(1);
    ct_iic_delay();
    CT_IIC_SDA(0);      /* START 信号: SCL 为高时, SDA 从高变低 */
    ct_iic_delay();
    CT_IIC_SCL(0);      /* 钳住 I2C 总线, 准备发送或接收数据 */
    ct_iic_delay();
}

/**
 * @brief       产生 I2C 停止信号
 * @param       无
 * @retval      无
 */
void ct_iic_stop(void)
{
    CT_IIC_SDA(0);      /* STOP 信号: SCL 为高时, SDA 从低变高 */
    ct_iic_delay();
    CT_IIC_SCL(1);
    ct_iic_delay();
    CT_IIC_SDA(1);      /* 释放 I2C 总线 */
    ct_iic_delay();
}

/**
 * @brief       等待从机应答信号
 * @param       无
 * @retval      1: 应答失败; 0: 应答成功
 */
uint8_t ct_iic_wait_ack(void)
{
    uint8_t waittime = 0;
    uint8_t rack = 0;

    CT_IIC_SDA(1);      /* 主机释放 SDA (从机拉低表示应答) */
    ct_iic_delay();
    CT_IIC_SCL(1);      /* SCL=1, 从机发送 ACK */
    ct_iic_delay();

    while (CT_READ_SDA) /* 等待应答 (SDA 被拉低) */
    {
        waittime++;

        if (waittime > 250)
        {
            ct_iic_stop();
            rack = 1;
            break;
        }

        ct_iic_delay();
    }

    CT_IIC_SCL(0);      /* SCL=0, ACK 结束 */
    ct_iic_delay();

    return rack;
}

/**
 * @brief       发送 ACK 应答
 * @param       无
 * @retval      无
 */
void ct_iic_ack(void)
{
    CT_IIC_SDA(0);      /* SCL 0→1 时 SDA=0 表示应答 */
    ct_iic_delay();
    CT_IIC_SCL(1);      /* 产生一个时钟 */
    ct_iic_delay();
    CT_IIC_SCL(0);
    ct_iic_delay();
    CT_IIC_SDA(1);      /* 主机释放 SDA */
    ct_iic_delay();
}

/**
 * @brief       发送 NACK (不应答)
 * @param       无
 * @retval      无
 */
void ct_iic_nack(void)
{
    CT_IIC_SDA(1);      /* SCL 0→1 时 SDA=1 表示不应答 */
    ct_iic_delay();
    CT_IIC_SCL(1);
    ct_iic_delay();
    CT_IIC_SCL(0);
    ct_iic_delay();
}

/**
 * @brief       I2C 发送一个字节
 * @param       data: 要发送的数据
 * @retval      无
 */
void ct_iic_send_byte(uint8_t data)
{
    uint8_t t;

    for (t = 0; t < 8; t++)
    {
        CT_IIC_SDA((data & 0x80) >> 7); /* 高位先发 */
        ct_iic_delay();
        CT_IIC_SCL(1);
        ct_iic_delay();
        CT_IIC_SCL(0);
        data <<= 1;                     /* 左移一位, 准备发送下一位 */
    }

    CT_IIC_SDA(1);                      /* 发送完成, 释放 SDA */
}

/**
 * @brief       I2C 读取一个字节
 * @param       ack: 1=读完发 ACK; 0=读完发 NACK
 * @retval      接收到的数据
 */
uint8_t ct_iic_read_byte(uint8_t ack)
{
    uint8_t i, receive = 0;

    for (i = 0; i < 8; i++ )            /* 接收 8 位数据 */
    {
        receive <<= 1;                  /* 高位在前 */
        CT_IIC_SCL(1);
        ct_iic_delay();

        if (CT_READ_SDA)
        {
            receive++;
        }

        CT_IIC_SCL(0);
        ct_iic_delay();
    }

    if (!ack)
    {
        ct_iic_nack();                  /* 发送 NACK */
    }
    else
    {
        ct_iic_ack();                   /* 发送 ACK */
    }

    return receive;                     /* 返回读取的数据 */
}
