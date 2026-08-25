/**
 * @file        gt9xxx.c
 * @version     V1.0
 * @brief       电容触摸控制器 - GT9xxx 系列驱动
 * @note        支持 GT9147 / GT917S / GT967 / GT968 / GT1151 / GT9271 等型号
 */

#include "string.h"
#include "./Hardware/LCD/lcd.h"
#include "./Hardware/TOUCH/touch.h"
#include "./Hardware/TOUCH/ctiic.h"
#include "./Hardware/TOUCH/gt9xxx.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"


/* 注意: GT9271 支持 10 点触摸, 其他芯片仅支持 5 点触摸 */
uint8_t g_gt_tnum = 5;      /* 默认支持的触摸点数 (5 点) */

/**
 * @brief       写 GT9xxx 寄存器
 * @param       reg: 起始寄存器地址 (16 位)
 * @param       buf: 数据缓冲区
 * @param       len: 数据长度
 * @retval      0: 成功; 1: 失败
 */
uint8_t gt9xxx_wr_reg(uint16_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;
    uint8_t ret = 0;

    ct_iic_start();
    ct_iic_send_byte(GT9XXX_CMD_WR);     /* 发送写命令 */
    ct_iic_wait_ack();
    ct_iic_send_byte(reg >> 8);          /* 发送高 8 位地址 */
    ct_iic_wait_ack();
    ct_iic_send_byte(reg & 0XFF);        /* 发送低 8 位地址 */
    ct_iic_wait_ack();

    for (i = 0; i < len; i++)
    {
        ct_iic_send_byte(buf[i]);        /* 发送数据 */
        ret = ct_iic_wait_ack();

        if (ret)break;
    }

    ct_iic_stop();                       /* 产生一个停止信号 */
    return ret;
}

/**
 * @brief       读 GT9xxx 寄存器
 * @param       reg: 起始寄存器地址 (16 位)
 * @param       buf: 数据缓冲区
 * @param       len: 数据长度
 * @retval      无
 */
void gt9xxx_rd_reg(uint16_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    ct_iic_start();
    ct_iic_send_byte(GT9XXX_CMD_WR);     /* 发送写命令 */
    ct_iic_wait_ack();
    ct_iic_send_byte(reg >> 8);          /* 发送高 8 位地址 */
    ct_iic_wait_ack();
    ct_iic_send_byte(reg & 0XFF);        /* 发送低 8 位地址 */
    ct_iic_wait_ack();
    ct_iic_start();
    ct_iic_send_byte(GT9XXX_CMD_RD);     /* 发送读命令 */
    ct_iic_wait_ack();

    for (i = 0; i < len; i++)
    {
        buf[i] = ct_iic_read_byte(i == (len - 1) ? 0 : 1);  /* 读取数据 */
    }

    ct_iic_stop();                       /* 产生一个停止信号 */
}

/**
 * @brief       初始化 GT9xxx 触摸控制器
 * @param       无
 * @retval      0: 初始化成功; 1: 初始化失败
 */
uint8_t gt9xxx_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;
    uint8_t temp[5];

    GT9XXX_RST_GPIO_CLK_ENABLE();                           /* GT_RST 引脚时钟使能 */
    GT9XXX_INT_GPIO_CLK_ENABLE();                           /* GT_INT 引脚时钟使能 */

    gpio_init_struct.Pin = GT9XXX_RST_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;            /* 推挽输出 */
    gpio_init_struct.Pull = GPIO_PULLUP;                    /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_MEDIUM;        /* 中速 */
    HAL_GPIO_Init(GT9XXX_RST_GPIO_PORT, &gpio_init_struct); /* 初始化 GT_RST */

    gpio_init_struct.Pin = GT9XXX_INT_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_INPUT;                /* 输入 */
    gpio_init_struct.Pull = GPIO_PULLUP;                    /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_MEDIUM;        /* 中速 */
    HAL_GPIO_Init(GT9XXX_INT_GPIO_PORT, &gpio_init_struct); /* 初始化 GT_INT */

    ct_iic_init();      /* 初始化电容触摸 I2C 总线 */
    GT9XXX_RST(0);      /* 复位 */
    delay_ms(30);
    GT9XXX_RST(1);      /* 释放复位 */
    delay_ms(30);

    /* GT_INT 设为浮空输入模式 */
    gpio_init_struct.Pin = GT9XXX_INT_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_INPUT;                /* 输入 */
    gpio_init_struct.Pull = GPIO_NOPULL;                    /* 浮空输入模式 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_MEDIUM;        /* 中速 */
    HAL_GPIO_Init(GT9XXX_INT_GPIO_PORT, &gpio_init_struct); /* 初始化 GT_INT */

    delay_ms(100);
    gt9xxx_rd_reg(GT9XXX_PID_REG, temp, 4);    /* 读取产品 ID */
    temp[4] = 0;

    /* CTP ID 打印 */             /* 打印 ID */
    /* 判断是否为已知的触摸 IC 型号 */
    if (strcmp((char *)temp, "911") && strcmp((char *)temp, "9147") && strcmp((char *)temp, "1158") && strcmp((char *)temp, "9271") && strcmp((char *)temp, "967"))
    {
        return 1;   /* 不是已知型号, 初始化失败, 检查硬件和时钟 */
    }

    if (strcmp((char *)temp, "9271") == 0)     /* ID==9271, 支持 10 点触摸 */
    {
         g_gt_tnum = 10;                       /* 使能 10 点触摸 */
    }

    temp[0] = 0X02;
    gt9xxx_wr_reg(GT9XXX_CTRL_REG, temp, 1);   /* 软复位 GT9XXX */

    delay_ms(10);

    temp[0] = 0X00;
    gt9xxx_wr_reg(GT9XXX_CTRL_REG, temp, 1);   /* 结束复位, 进入正常模式 */

    return 0;
}

/* GT9XXX 10 个触摸点 (最大) 对应寄存器地址表 */
const uint16_t GT9XXX_TPX_TBL[10] =
{
    GT9XXX_TP1_REG, GT9XXX_TP2_REG, GT9XXX_TP3_REG, GT9XXX_TP4_REG, GT9XXX_TP5_REG,
    GT9XXX_TP6_REG, GT9XXX_TP7_REG, GT9XXX_TP8_REG, GT9XXX_TP9_REG, GT9XXX_TP10_REG,
};

/**
 * @brief       扫描触摸控制器 (采用查询方式)
 * @param       mode: 兼容电阻屏 (未使用滤波参数)
 * @retval      当前触摸状态
 *   @arg       0: 触摸无触摸
 *   @arg       1: 触摸有触摸
 */
uint8_t gt9xxx_scan(uint8_t mode)
{
    uint8_t buf[4];
    uint8_t i = 0;
    uint8_t res = 0;
    uint16_t temp;
    uint16_t tempsta;
    static uint8_t t = 0;                           /* 控制查询次数, 降低 CPU 占用率 */
    t++;

    if ((t % 10) == 0 || t < 10)                    /* 空闲时每 10 次扫描才查询一次 */
    {
        gt9xxx_rd_reg(GT9XXX_GSTID_REG, &mode, 1);  /* 读取触摸状态 */

        if ((mode & 0X80) && ((mode & 0XF) <= g_gt_tnum))
        {
            i = 0;
            gt9xxx_wr_reg(GT9XXX_GSTID_REG, &i, 1); /* 清除标志 */
        }

        if ((mode & 0XF) && ((mode & 0XF) <= g_gt_tnum))
        {
            temp = 0XFFFF << (mode & 0XF);          /* 将触摸点数转为位标记, 匹配 tp_dev.sta 格式 */
            tempsta = tp_dev.sta;                   /* 保存当前 tp_dev.sta 值 */
            tp_dev.sta = (~temp) | TP_PRES_DOWN | TP_CATH_PRES;
            tp_dev.x[g_gt_tnum - 1] = tp_dev.x[0];  /* 备份第 0 点坐标到最后一个位置 */
            tp_dev.y[g_gt_tnum - 1] = tp_dev.y[0];

            for (i = 0; i < g_gt_tnum; i++)
            {
                if (tp_dev.sta & (1 << i))                      /* 触摸点有效? */
                {
                    gt9xxx_rd_reg(GT9XXX_TPX_TBL[i], buf, 4);   /* 读取 XY 坐标值 */

                    if (lcddev.id == 0X5510 || lcddev.id == 0X5310 || lcddev.id == 0X7796 || lcddev.id == 0X7789 || lcddev.id == 0X9806)   /* MCU 屏 (SPI 接口) */
                    {
                        if (tp_dev.touchtype & 0X01)            /* 横屏 (X/Y 轴交换) */
                        {
                            tp_dev.x[i] = lcddev.width - (((uint16_t)buf[3] << 8) + buf[2]);
                            tp_dev.y[i] = ((uint16_t)buf[1] << 8) + buf[0];
                        }
                        else
                        {
                            tp_dev.x[i] = ((uint16_t)buf[1] << 8) + buf[0];
                            tp_dev.y[i] = ((uint16_t)buf[3] << 8) + buf[2];
                        }
                    }
                    else     /* 其他型号屏 */
                    {
                        if (tp_dev.touchtype & 0X01)            /* 横屏 */
                        {
                            tp_dev.x[i] = ((uint16_t)buf[1] << 8) + buf[0];
                            tp_dev.y[i] = ((uint16_t)buf[3] << 8) + buf[2];
                        }
                        else
                        {
                            tp_dev.x[i] = lcddev.width - (((uint16_t)buf[3] << 8) + buf[2]);
                            tp_dev.y[i] = ((uint16_t)buf[1] << 8) + buf[0];
                        }
                    }
                }
            }

            res = 1;

            if (tp_dev.x[0] > lcddev.width || tp_dev.y[0] > lcddev.height)  /* 非法坐标 (超出屏幕范围) */
            {
                if ((mode & 0XF) > 1)       /* 多点触摸时, 用第二个点的坐标替代第一个点 */
                {
                    tp_dev.x[0] = tp_dev.x[1];
                    tp_dev.y[0] = tp_dev.y[1];
                    t = 0;                  /* 复位计数 */
                }
                else                        /* 单点越界, 放弃此次数据 (恢复原值) */
                {
                    tp_dev.x[0] = tp_dev.x[g_gt_tnum - 1];
                    tp_dev.y[0] = tp_dev.y[g_gt_tnum - 1];
                    mode = 0X80;
                    tp_dev.sta = tempsta;   /* 恢复 tp_dev.sta */
                }
            }
            else
            {
                t = 0;                      /* 复位计数 */
            }
        }
    }

    if ((mode & 0X8F) == 0X80)              /* 无触摸点按下 */
    {
        if (tp_dev.sta & TP_PRES_DOWN)      /* 之前是按下状态 */
        {
            tp_dev.sta &= ~TP_PRES_DOWN;    /* 标记松开 */
        }
        else                                /* 之前未按下 */
        {
            tp_dev.x[0] = 0xffff;
            tp_dev.y[0] = 0xffff;
            tp_dev.sta &= 0XE000;           /* 清除触摸点有效标记 */
        }
    }

    if (t > 240) t = 10;                    /* 重新从 10 开始计数 */

    return res;
}
