/**
 * @file        mlx90640.c
 * @brief       MLX90640 软件 I2C 驱动 (bit-bang)
 *              PB8=SCL, PB9=SDA, 外接 4.7KΩ 上拉电阻
 */
#include "mlx90640.h"
#include "./SYSTEM/delay/delay.h"

/* GPIO 位操作宏 */
#define SCL_H()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET)
#define SCL_L()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET)
#define SDA_H()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_SET)
#define SDA_L()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET)
#define SDA_RD() HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9)

/* ---- I2C 时序原语 ---- */

/* 起始信号: SCL=H 时 SDA 从 H→L */
static void i2c_start(void)
{
    SDA_H(); delay_us(2);
    SCL_H(); delay_us(2);
    SDA_L(); delay_us(2);
    SCL_L(); delay_us(2);
}

/* 停止信号: SCL=H 时 SDA 从 L→H */
static void i2c_stop(void)
{
    SDA_L(); delay_us(2);
    SCL_H(); delay_us(2);
    SDA_H(); delay_us(2);
}

/* 等待从机 ACK (SDA 被拉低) */
static int i2c_wait_ack(void)
{
    SDA_H();
    SCL_H();
    delay_us(2);
    int ack = SDA_RD();     /* 读到 0 = ACK, 1 = NACK */
    SCL_L();
    return ack;
}

/* 发送一个字节 (MSB 先发) */
static void i2c_send_byte(uint8_t b)
{
    for (int i = 0; i < 8; i++) {
        if (b & 0x80) SDA_H(); else SDA_L();
        delay_us(1);
        SCL_H(); delay_us(1);
        SCL_L(); delay_us(1);
        b <<= 1;
    }
}

/* 读取一个字节, ack=1 表示读完发 ACK, ack=0 发 NACK */
static uint8_t i2c_read_byte(int ack)
{
    uint8_t b = 0;
    SDA_H();                    /* 释放 SDA, 让从机控制 */
    for (int i = 0; i < 8; i++) {
        b <<= 1;
        delay_us(1);
        SCL_H(); delay_us(1);
        if (SDA_RD()) b |= 1;
        SCL_L();
    }
    if (ack) SDA_L(); else SDA_H();     /* 发送 ACK / NACK */
    delay_us(1);
    SCL_H(); delay_us(1);
    SCL_L();
    SDA_H();
    return b;
}

/* ---- 总线恢复（发 9 个时钟脉冲直到 SDA 被释放） ---- */
static void bus_recovery(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef g = {0};
    g.Pin   = GPIO_PIN_8 | GPIO_PIN_9;
    g.Mode  = GPIO_MODE_OUTPUT_OD;
    g.Pull  = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &g);

    SCL_L(); SDA_L();
    delay_us(100);

    for (int i = 0; i < 9; i++) {
        SCL_H(); delay_us(10);
        if (SDA_RD()) break;        /* SDA 被释放，恢复完成 */
        SCL_L(); delay_us(10);
    }

    SDA_L(); delay_us(10);
    SCL_H(); delay_us(10);
    SDA_H(); delay_us(10);
}

/* ---- 初始化 GPIO 为开漏输出 + 上拉 ---- */
void mlx90640_init(void)
{
    bus_recovery();

    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef g = {0};
    g.Pin   = GPIO_PIN_8 | GPIO_PIN_9;
    g.Mode  = GPIO_MODE_OUTPUT_OD;
    g.Pull  = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &g);

    SDA_H(); SCL_H();
    delay_us(100);
}

/* ---- I2C 连续读取 nWords 个 16-bit 字 ---- */
int MLX90640_I2CRead(uint8_t slaveAddr, uint16_t startAddress,
                     uint16_t nWords, uint16_t *data)
{
    uint8_t *bp = (uint8_t *)data;
    uint16_t nBytes = nWords * 2U;

    /* 第1步: 写寄存器地址 */
    i2c_start();
    i2c_send_byte((uint8_t)(slaveAddr << 1));
    if (i2c_wait_ack()) { i2c_stop(); return -1; }
    i2c_send_byte((uint8_t)(startAddress >> 8));
    if (i2c_wait_ack()) { i2c_stop(); return -1; }
    i2c_send_byte((uint8_t)(startAddress & 0xFF));
    if (i2c_wait_ack()) { i2c_stop(); return -1; }

    /* 第2步: 重复起始 + 读数据 */
    i2c_start();
    i2c_send_byte((uint8_t)((slaveAddr << 1) | 1));
    if (i2c_wait_ack()) { i2c_stop(); return -1; }

    for (uint16_t i = 0; i < nBytes; i++)
        bp[i] = i2c_read_byte(i < nBytes - 1);
    i2c_stop();

    /* 字节序翻转 (MLX90640 EEPROM 是 big-endian) */
    for (uint16_t i = 0; i < nBytes; i += 2) {
        uint8_t t  = bp[i];
        bp[i]      = bp[i + 1];
        bp[i + 1]  = t;
    }
    return 0;
}

/* ---- I2C 写入一个 16-bit 字 ---- */
int MLX90640_I2CWrite(uint8_t slaveAddr, uint16_t writeAddress, uint16_t data)
{
    i2c_start();
    i2c_send_byte((uint8_t)(slaveAddr << 1));
    if (i2c_wait_ack()) { i2c_stop(); return -1; }
    i2c_send_byte((uint8_t)(writeAddress >> 8));
    if (i2c_wait_ack()) { i2c_stop(); return -1; }
    i2c_send_byte((uint8_t)(writeAddress & 0xFF));
    if (i2c_wait_ack()) { i2c_stop(); return -1; }
    i2c_send_byte((uint8_t)(data >> 8));
    if (i2c_wait_ack()) { i2c_stop(); return -1; }
    i2c_send_byte((uint8_t)(data & 0xFF));
    if (i2c_wait_ack()) { i2c_stop(); return -1; }
    i2c_stop();
    return 0;
}
