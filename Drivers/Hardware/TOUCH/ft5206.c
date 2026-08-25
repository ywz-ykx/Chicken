/**
 * @file        ft5206.c
 * @version     V1.0
 * @brief       电容触摸控制器 - FT5206/FT5426 驱动
 */

#include "string.h"
#include "./Hardware/LCD/lcd.h"
#include "./Hardware/TOUCH/touch.h"
#include "./Hardware/TOUCH/ctiic.h"
#include "./Hardware/TOUCH/ft5206.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"


/**
 * @brief       写 FT5206 寄存器
 * @param       reg: 起始寄存器地址
 * @param       buf: 数据缓冲区
 * @param       len: 数据长度
 * @retval      0: 成功; 1: 失败
 */
uint8_t ft5206_wr_reg(uint16_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;
    uint8_t ret = 0;

    ct_iic_start();
    ct_iic_send_byte(FT5206_CMD_WR);     /* 发送写命令 */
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
 * @brief       读 FT5206 寄存器
 * @param       reg: 起始寄存器地址
 * @param       buf: 数据缓冲区
 * @param       len: 数据长度
 * @retval      无
 */
void ft5206_rd_reg(uint16_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    ct_iic_start();
    ct_iic_send_byte(FT5206_CMD_WR);     /* 发送写命令 */
    ct_iic_wait_ack();
    ct_iic_send_byte(reg & 0XFF);        /* 发送低 8 位地址 */
    ct_iic_wait_ack();
    ct_iic_start();
    ct_iic_send_byte(FT5206_CMD_RD);     /* 发送读命令 */
    ct_iic_wait_ack();

    for (i = 0; i < len; i++)
    {
        buf[i] = ct_iic_read_byte(i == (len - 1) ? 0 : 1);  /* 读取数据 */
    }

    ct_iic_stop();                       /* 产生一个停止信号 */
}

/**
 * @brief       初始化 FT5206 触摸控制器
 * @param       无
 * @retval      0: 初始化成功; 1: 初始化失败
 */
uint8_t ft5206_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;
    uint8_t temp[2];

    FT5206_RST_GPIO_CLK_ENABLE();                           /* FT_RST 引脚时钟使能 */
    FT5206_INT_GPIO_CLK_ENABLE();                           /* FT_INT 引脚时钟使能 */

    gpio_init_struct.Pin = FT5206_RST_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;            /* 推挽输出 */
    gpio_init_struct.Pull = GPIO_PULLUP;                    /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_MEDIUM;        /* 中速 */
    HAL_GPIO_Init(FT5206_RST_GPIO_PORT, &gpio_init_struct); /* 初始化 FT_RST */

    gpio_init_struct.Pin = FT5206_INT_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_INPUT;                /* 输入 */
    gpio_init_struct.Pull = GPIO_PULLUP;                    /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_MEDIUM;        /* 中速 */
    HAL_GPIO_Init(FT5206_INT_GPIO_PORT, &gpio_init_struct); /* 初始化 FT_INT */

    ct_iic_init();      /* 初始化电容触摸 I2C 总线 */
    FT5206_RST(0);      /* 复位 */
    delay_ms(20);
    FT5206_RST(1);      /* 释放复位 */
    delay_ms(50);
    temp[0] = 0;
    ft5206_wr_reg(FT5206_DEVIDE_MODE, temp, 1);   /* 正常操作模式 */
    ft5206_wr_reg(FT5206_ID_G_MODE, temp, 1);     /* 查询模式 */
    temp[0] = 22;                                 /* 触摸有效值: 22 (越小越灵敏) */
    ft5206_wr_reg(FT5206_ID_G_THGROUP, temp, 1);  /* 设置触摸有效值 */
    temp[0] = 12;                                 /* 激活周期, 最小值 12, 典型值 14 */
    ft5206_wr_reg(FT5206_ID_G_PERIODACTIVE, temp, 1);

    /* 读取版本号，参考值: 0x3003 */
    ft5206_rd_reg(FT5206_ID_G_LIB_VERSION, &temp[0], 2);

    if ((temp[0] == 0X30 && temp[1] == 0X03) || temp[1] == 0X01 || temp[1] == 0X02 || (temp[0] == 0x0 && temp[1] == 0X0))   /* 版本: 0x3003 / 0x0001 / 0x0002 / CST340 */
    {
        /* CTP ID 正确 */
        return 0;
    }

    return 1;
}

/* FT5206 5 个触摸点对应寄存器地址表 */
const uint16_t FT5206_TPX_TBL[5] = {FT5206_TP1_REG, FT5206_TP2_REG, FT5206_TP3_REG, FT5206_TP4_REG, FT5206_TP5_REG};

/**
 * @brief       扫描触摸控制器 (采用查询方式)
 * @param       mode: 0=屏幕坐标扫描, 兼容电阻屏 (未使用滤波参数)
 * @retval      当前触摸状态
 *   @arg       0: 触摸无触摸
 *   @arg       1: 触摸有触摸
 */
uint8_t ft5206_scan(uint8_t mode)
{
    uint8_t sta = 0;
    uint8_t buf[4];
    uint8_t i = 0;
    uint8_t res = 0;
    uint16_t temp;
    static uint8_t t = 0;   /* 控制查询次数, 从而降低 CPU 占用率 */

    t++;

    if ((t % 10) == 0 || t < 10)   /* 空闲时每 10 次扫描才查询一次, 节省 CPU */
    {
        ft5206_rd_reg(FT5206_REG_NUM_FINGER, &sta, 1);          /* 读取触摸状态 */

        if ((sta & 0XF) && ((sta & 0XF) < 6))
        {
            temp = 0XFFFF << (sta & 0XF);                       /* 将触摸点数转换为位标记, 匹配 tp_dev.sta 格式 */
            tp_dev.sta = (~temp) | TP_PRES_DOWN | TP_CATH_PRES;
            delay_ms(4);                                        /* 需要延时以保证触摸按下状态被正确读取 */

            for (i = 0; i < 5; i++)
            {
                if (tp_dev.sta & (1 << i))                      /* 触摸点有效? */
                {
                    ft5206_rd_reg(FT5206_TPX_TBL[i], buf, 4);   /* 读取 XY 坐标值 */

                    if (tp_dev.touchtype & 0X01)                /* 横屏 (X/Y 轴交换) */
                    {
                        tp_dev.y[i] = ((uint16_t)(buf[0] & 0X0F) << 8) + buf[1];
                        tp_dev.x[i] = ((uint16_t)(buf[2] & 0X0F) << 8) + buf[3];
                    }
                    else
                    {
                        tp_dev.x[i] = lcddev.width - (((uint16_t)(buf[0] & 0X0F) << 8) + buf[1]);
                        tp_dev.y[i] = ((uint16_t)(buf[2] & 0X0F) << 8) + buf[3];
                    }

                    if ((buf[0] & 0XF0) != 0X80) tp_dev.x[i] = tp_dev.y[i] = 0; /* 不是 contact 事件, 标记为无效 */
                }
            }

            res = 1;

            if (tp_dev.x[0] == 0 && tp_dev.y[0] == 0) sta = 0;   /* 所有数据都是 0, 放弃此次数据 */

            t = 0;  /* 复位计数, 连续触摸时提高扫描频率 */
        }
    }

    if ((sta & 0X1F) == 0)                   /* 无触摸点按下 */
    {
        if (tp_dev.sta & TP_PRES_DOWN)       /* 之前是按下状态 */
        {
            tp_dev.sta &= ~TP_PRES_DOWN;     /* 标记松开 */
        }
        else                                 /* 之前未按下 */
        {
            tp_dev.x[0] = 0xffff;
            tp_dev.y[0] = 0xffff;
            tp_dev.sta &= 0XE000;            /* 清除触摸点有效标记 */
        }
    }

    if (t > 240)
    {
        t = 10;                              /* 重新从 10 开始计数 */
    }

    return res;
}
