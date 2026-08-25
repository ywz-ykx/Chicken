/**
 * @file        sdram.c
 * @version     V1.0
 * @brief       SDRAM 驱动初始化及读写函数
 */

#include "./Hardware/SDRAM/sdram.h"
#include "./SYSTEM/delay/delay.h"


SDRAM_HandleTypeDef g_sdram_handle;                                           /* SDRAM 句柄 */

/**
 * @brief       初始化 SDRAM
 * @param       无
 * @retval      无
 */
void sdram_init(void)
{
    FMC_SDRAM_TimingTypeDef sdram_timing;

    g_sdram_handle.Instance = FMC_SDRAM_DEVICE;                               /* SDRAM BANK5,6 */
    g_sdram_handle.Init.SDBank = FMC_SDRAM_BANK1;                             /* 第一个 SDRAM BANK */
    g_sdram_handle.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_9;       /* 9 位列地址 */
    g_sdram_handle.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_13;            /* 13 位行地址 */
    g_sdram_handle.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_16;         /* 16 位数据宽度 */
    g_sdram_handle.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;    /* 4 个 BANK */
    g_sdram_handle.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_2;                 /* CAS 延迟 2 个周期 */
    g_sdram_handle.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE; /* 失能写保护 */
    g_sdram_handle.Init.SDClockPeriod = FMC_SDRAM_CLOCK_PERIOD_2;             /* SDRAM 时钟 = fmc_ker_ck/2 = 220/2 = 110MHz */
    g_sdram_handle.Init.ReadBurst = FMC_SDRAM_RBURST_ENABLE;                  /* 使能突发读 */
    g_sdram_handle.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_1;              /* 读通道延迟 1 个 fmc_ker_ck 周期 */

    sdram_timing.LoadToActiveDelay = 2;                                       /* 加载到激活延迟: 2 周期 */
    sdram_timing.ExitSelfRefreshDelay = 8;                                    /* 退出自刷新延迟: 8 周期 */
    sdram_timing.SelfRefreshTime = 7;                                         /* 自刷新时间: 7 周期 */
    sdram_timing.RowCycleDelay = 7;                                           /* 行循环延迟: 7 周期 */
    sdram_timing.WriteRecoveryTime = 2;                                       /* 恢复延迟: 2 周期 */
    sdram_timing.RPDelay = 2;                                                 /* 行预充电延迟: 2 周期 */
    sdram_timing.RCDDelay = 2;                                                /* 行到列延迟: 2 周期 */
    HAL_SDRAM_Init(&g_sdram_handle, &sdram_timing);

    sdram_initialization_sequence();                                          /* 执行 SDRAM 初始化序列 */

    /**
     * 刷新频率计数器(以 SDCLK 频率计算), 计算方法:
     * COUNT = SDRAM 刷新周期 / 行数 - 20 = SDRAM 刷新周期(us) × SDCLK 频率(MHz) / 行数
     * 本 SDRAM 刷新周期为 64ms, SDCLK = 220/2 = 110MHz, 行数为 8192 (2^13)
     * COUNT = 64 × 1000 × 110 / 8192 - 20 = 839
     */
    HAL_SDRAM_ProgramRefreshRate(&g_sdram_handle, 839);                       /* 设置刷新频率计数器 */
}

/**
 * @brief       执行 SDRAM 初始化序列
 * @param       无
 * @retval      无
 */
void sdram_initialization_sequence(void)
{
    uint32_t temp = 0;

    /* SDRAM 控制器初始化完毕之后, 需要按如下顺序初始化 SDRAM */
    sdram_send_cmd(0, FMC_SDRAM_CMD_CLK_ENABLE, 1, 0);                /* 时钟配置使能 */
    delay_us(500);                                                    /* 延时至少 200us */
    sdram_send_cmd(0, FMC_SDRAM_CMD_PALL, 1, 0);                      /* 预充电所有存储区 */
    sdram_send_cmd(0, FMC_SDRAM_CMD_AUTOREFRESH_MODE, 8, 0);          /* 自动刷新 8 次 */

    /* 模式寄存器: bit0~2=突发长度, bit3=突发类型, bit4~6=CAS 延迟, bit7~8=操作模式, bit9=写突发模式, bit10~11=保留 */
    temp = (uint32_t)SDRAM_MODEREG_BURST_LENGTH_1  |                  /* 突发长度: 1 */
              SDRAM_MODEREG_BURST_TYPE_SEQUENTIAL  |                  /* 突发类型: 顺序 */
              SDRAM_MODEREG_CAS_LATENCY_2          |                  /* CAS 延迟: 2 */
              SDRAM_MODEREG_OPERATING_MODE_STANDARD|                  /* 操作模式: 标准 */
              SDRAM_MODEREG_WRITEBURST_MODE_SINGLE;                   /* 写突发模式: 单点 */
    sdram_send_cmd(0, FMC_SDRAM_CMD_LOAD_MODE, 1, temp);              /* 加载模式寄存器 */
}

/**
 * @brief       SDRAM 底层 MSP 初始化 (时钟使能, GPIO 配置)
 * @note        此函数会被 HAL_SDRAM_Init() 调用
 * @param       hsdram: SDRAM 句柄
 * @retval      无
 */
void HAL_SDRAM_MspInit(SDRAM_HandleTypeDef *hsdram)
{
    GPIO_InitTypeDef gpio_init_struct;

    __HAL_RCC_FMC_CLK_ENABLE();                  /* 使能 FMC 时钟 */
    __HAL_RCC_GPIOC_CLK_ENABLE();                /* 使能 GPIOC 时钟 */
    __HAL_RCC_GPIOD_CLK_ENABLE();                /* 使能 GPIOD 时钟 */
    __HAL_RCC_GPIOE_CLK_ENABLE();                /* 使能 GPIOE 时钟 */
    __HAL_RCC_GPIOF_CLK_ENABLE();                /* 使能 GPIOF 时钟 */
    __HAL_RCC_GPIOG_CLK_ENABLE();                /* 使能 GPIOG 时钟 */
    __HAL_RCC_GPIOH_CLK_ENABLE();                /* 使能 GPIOH 时钟 */

    gpio_init_struct.Pin = GPIO_PIN_0;
    gpio_init_struct.Mode = GPIO_MODE_AF_PP;     /* 复用推挽输出 */
    gpio_init_struct.Pull = GPIO_PULLUP;         /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;  /* 超高速 */
    gpio_init_struct.Alternate = GPIO_AF12_FMC;  /* 复用为 FMC */
    HAL_GPIO_Init(GPIOC, &gpio_init_struct);     /* 初始化 PC0 */

    gpio_init_struct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOD, &gpio_init_struct);     /* 初始化 PD0,1,8,9,10,14,15 */

    gpio_init_struct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOE, &gpio_init_struct);     /* 初始化 PE0,1,7~15 */

    gpio_init_struct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOF, &gpio_init_struct);     /* 初始化 PF0~5,11~15 */

    gpio_init_struct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_8 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOG, &gpio_init_struct);     /* 初始化 PG0,1,2,4,5,8,15 */

    gpio_init_struct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    HAL_GPIO_Init(GPIOH, &gpio_init_struct);     /* 初始化 PH2,3 */
}

/**
 * @brief       向 SDRAM 发送命令
 * @param       bankx: 0 = 从 BANK5 控制; 1 = 从 BANK6 控制
 * @param       cmd: 命令 (0=正常模式, 1=时钟使能, 2=预充电所有, 3=自动刷新, 4=加载模式寄存器, 5=自刷新, 6=断电)
 * @param       refresh: 自刷新次数 (cmd=FMC_SDRAM_CMD_AUTOREFRESH_MODE 时有效)
 * @param       regval: 模式寄存器定义值
 * @retval      0: 正常; 1: 失败
 */
uint8_t sdram_send_cmd(uint8_t bankx, uint8_t cmd, uint8_t refresh, uint16_t regval)
{
    uint32_t target_bank = 0;
    FMC_SDRAM_CommandTypeDef command;

    if (bankx == 0)
    {
        target_bank = FMC_SDRAM_CMD_TARGET_BANK1;
    }
    else if (bankx == 1)
    {
        target_bank = FMC_SDRAM_CMD_TARGET_BANK2;
    }

    command.CommandMode = cmd;                                              /* 命令 */
    command.CommandTarget = target_bank;                                    /* 目标 SDRAM 存储区域 */
    command.AutoRefreshNumber = refresh;                                    /* 自刷新次数 */
    command.ModeRegisterDefinition = regval;                                /* 模式寄存器值 */

    if (HAL_SDRAM_SendCommand(&g_sdram_handle, &command, 0X1000) == HAL_OK) /* 向 SDRAM 发送命令 */
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

/**
 * @brief       从 SDRAM 指定地址(writeaddr + BANK5_SDRAM_ADDR)开始, 连续写入 n 个字节
 * @param       pbuf: 字节指针
 * @param       writeaddr: 要写入的地址偏移
 * @param       n: 要写入的字节数
 * @retval      无
*/
void fmc_sdram_write_buffer(uint8_t *pbuf, uint32_t writeaddr, uint32_t n)
{
    for (; n != 0; n--)
    {
        *(volatile uint8_t *)(BANK5_SDRAM_ADDR + writeaddr) = *pbuf;
        writeaddr++;
        pbuf++;
    }
}

/**
 * @brief       从 SDRAM 指定地址(readaddr + BANK5_SDRAM_ADDR)开始, 连续读取 n 个字节
 * @param       pbuf: 字节指针
 * @param       readaddr: 要读取的起始地址偏移
 * @param       n: 要读取的字节数
 * @retval      无
*/
void fmc_sdram_read_buffer(uint8_t *pbuf, uint32_t readaddr, uint32_t n)
{
    for (; n != 0; n--)
    {
        *pbuf++ = *(volatile uint8_t *)(BANK5_SDRAM_ADDR + readaddr);
        readaddr++;
    }
}
