/**
 * @file        ltdc.c
 * @version     V1.0
 * @brief       LTDC (LCD-TFT 显示控制器) 驱动
 */

#include "./Hardware/LCD/ltdc.h"
#include "./Hardware/LCD/lcd.h"
#include "./SYSTEM/delay/delay.h"


LTDC_HandleTypeDef  g_ltdc_handle;       /* LTDC 句柄 */
DMA2D_HandleTypeDef g_dma2d_handle;      /* DMA2D 句柄 */

#if !(__ARMCC_VERSION >= 6010050)        /* 非 AC6 编译器 (AC5) */

/* 根据不同颜色格式, 定义帧缓冲数组 */
#if LTDC_PIXFORMAT == LTDC_PIXFORMAT_ARGB8888 || LTDC_PIXFORMAT == LTDC_PIXFORMAT_RGB888
    uint32_t ltdc_lcd_framebuf[1280][800] __attribute__((at(LTDC_FRAME_BUF_ADDR)));  /* 最大分辨率时 LTDC 帧缓冲区大小 */
#else
    uint16_t ltdc_lcd_framebuf[1280][800] __attribute__((at(LTDC_FRAME_BUF_ADDR)));  /* 最大分辨率时 LTDC 帧缓冲区大小 */
    //uint16_t ltdc_lcd_framebuf1[1280][800] __attribute__((at(LTDC_FRAME_BUF_ADDR + 1280 * 800 * 2))); /* 使用 LTDC 第2层时需要 (默认只用 LTDC 第1层) */
#endif

#else      /* 使用 AC6 编译器 */

#if LTDC_PIXFORMAT == LTDC_PIXFORMAT_ARGB8888 || LTDC_PIXFORMAT == LTDC_PIXFORMAT_RGB888
    uint32_t ltdc_lcd_framebuf[1280][800] __attribute__((section(".bss.ARM.__at_0XC0000000")));  /* 最大分辨率时 LTDC 帧缓冲区大小 */
#else
    uint16_t ltdc_lcd_framebuf[1280][800] __attribute__((section(".bss.ARM.__at_0XC0000000")));  /* 最大分辨率时 LTDC 帧缓冲区大小 */
#endif

#endif


uint32_t *g_ltdc_framebuf[2];              /* LTDC LCD 帧缓冲区指针, 分别指向对应大小的内存区域 */
_ltdc_dev lcdltdc;                         /* 管理 LCD LTDC 重要参数 */


/**
 * @brief       LTDC 开关
 * @param       sw   : 1=开; 0=关
 * @retval      无
 */
void ltdc_switch(uint8_t sw)
{
    if (sw)
    {
        __HAL_LTDC_ENABLE(&g_ltdc_handle);   /* 开启 LTDC */
    }
    else
    {
        __HAL_LTDC_DISABLE(&g_ltdc_handle);  /* 关闭 LTDC */
    }
}

/**
 * @brief       LTDC 层开关
 * @param       layerx      : 0=第一层; 1=第二层
 * @param       sw          : 1=开; 0=关
 * @retval      无
 */
void ltdc_layer_switch(uint8_t layerx, uint8_t sw)
{
    if (sw)
    {
        __HAL_LTDC_LAYER_ENABLE(&g_ltdc_handle, layerx);   /* 开启 layerx */
    }
    else
    {
        __HAL_LTDC_LAYER_DISABLE(&g_ltdc_handle, layerx);  /* 关闭 layerx */
    }

    __HAL_LTDC_RELOAD_CONFIG(&g_ltdc_handle);              /* 重新加载配置 */
}

/**
 * @brief       LTDC 选择层
 * @param       layerx   : 层编号: 0=第一层; 1=第二层
 * @retval      无
 */
void ltdc_select_layer(uint8_t layerx)
{
    lcdltdc.activelayer = layerx;
}

/**
 * @brief       LTDC 显示方向设置
 * @param       dir         : 0=竖屏; 1=横屏
 * @retval      无
 */
void ltdc_display_dir(uint8_t dir)
{
    lcdltdc.dir = dir;     /* 显示方向 */

    if (dir == 0)          /* 竖屏 */
    {
        lcdltdc.width = lcdltdc.pheight;
        lcdltdc.height = lcdltdc.pwidth;
    }
    else if (dir == 1)     /* 横屏 */
    {
        lcdltdc.width = lcdltdc.pwidth;
        lcdltdc.height = lcdltdc.pheight;
    }
}

/**
 * @brief       LTDC 画点函数 (直接写帧缓冲)
 * @param       x,y         : 写入坐标
 * @param       color       : 颜色值
 * @retval      无
 */
void ltdc_draw_point(uint16_t x, uint16_t y, uint32_t color)
{
#if LTDC_PIXFORMAT == LTDC_PIXFORMAT_ARGB8888

    if (lcdltdc.dir)    /* 横屏 */
    {
        *(uint32_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * y + x)) = color;
    }
    else                /* 竖屏 */
    {
        *(uint32_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y)) = color;
    }

#elif LTDC_PIXFORMAT == LTDC_PIXFORMAT_RGB888

    if (lcdltdc.dir)    /* 横屏 */
    {
        *(uint16_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * y + x)) = color;
        *(uint8_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * y + x) + 2) = color >> 16;
    }
    else                /* 竖屏 */
    {
        *(uint16_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y)) = color;
        *(uint8_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y) + 2) = color >> 16;
    }

#else

    if (lcdltdc.dir)    /* 横屏 */
    {
        *(uint16_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * y + x)) = color;
    }
    else                /* 竖屏 */
    {
        *(uint16_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y)) = color;
    }

#endif
}

/**
 * @brief       LTDC 读点函数
 * @param       x,y       : 读取坐标
 * @retval      颜色值
 */
uint32_t ltdc_read_point(uint16_t x, uint16_t y)
{
#if LTDC_PIXFORMAT == LTDC_PIXFORMAT_ARGB8888

    if (lcdltdc.dir)    /* 横屏 */
    {
        return *(uint32_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * y + x));
    }
    else                /* 竖屏 */
    {
        return *(uint32_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y));
    }

#elif LTDC_PIXFORMAT == LTDC_PIXFORMAT_RGB888

    if (lcdltdc.dir)    /* 横屏 */
    {
        return *(uint32_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * y + x)) & 0XFFFFFF;
    }
    else                /* 竖屏 */
    {
        return *(uint32_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y)) & 0XFFFFFF;
    }

#else

    if (lcdltdc.dir)    /* 横屏 */
    {
        return *(uint16_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * y + x));
    }
    else                /* 竖屏 */
    {
        return *(uint16_t *)((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y));
    }

#endif
}

/**
 * @brief       LTDC 矩形填充, 通过 DMA2D 加速
 * @note        (sx,sy),(ex,ey): 矩形对角坐标, 区域大小为: (ex - sx + 1) * (ey - sy + 1)
 *              注意: sx,ex 不能大于 lcddev.width - 1; sy,ey 不能大于 lcddev.height - 1
 * @param       sx,sy       : 起始坐标
 * @param       ex,ey       : 结束坐标
 * @param       color       : 填充颜色
 * @retval      无
 */
void ltdc_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color)
{
    uint32_t psx, psy, pex, pey;        /* 以 LCD 面板为基准坐标系, 会根据屏幕方向变化 */
    uint32_t timeout = 0;
    uint16_t offline;
    uint32_t addr;

    /* 坐标系转换 */
    if (lcdltdc.dir)                    /* 横屏 */
    {
        psx = sx;
        psy = sy;
        pex = ex;
        pey = ey;
    }
    else                                /* 竖屏 */
    {
        if (ex >= lcdltdc.pheight)
        {
            ex = lcdltdc.pheight - 1;   /* 限制范围 */
        }

        if (sx >= lcdltdc.pheight)
        {
            sx = lcdltdc.pheight - 1;   /* 限制范围 */
        }

        psx = sy;
        psy = lcdltdc.pheight - ex - 1;
        pex = ey;
        pey = lcdltdc.pheight - sx - 1;
    }

    offline = lcdltdc.pwidth - (pex - psx + 1);   /* 行偏移: 当前行最后一个像素到下一行第一个像素之间的像素数目 */
    addr = ((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * psy + psx));

    __HAL_RCC_DMA2D_CLK_ENABLE();                             /* 使能 DMA2D 时钟 */

    DMA2D->CR &= ~(DMA2D_CR_START);                           /* 先停止 DMA2D */
    DMA2D->CR = DMA2D_R2M;                                    /* 寄存器到存储器模式 */
    DMA2D->OPFCCR = LTDC_PIXFORMAT;                           /* 设置颜色格式 */
    DMA2D->OOR = offline;                                     /* 设置行偏移 */

    DMA2D->OMAR = addr;                                       /* 输出存储器地址 */
    DMA2D->NLR = (pey - psy + 1) | ((pex - psx + 1) << 16);   /* 设定行列寄存器 */
    DMA2D->OCOLR = color;                                     /* 设定输出颜色寄存器 */
    DMA2D->CR |= DMA2D_CR_START;                              /* 启动 DMA2D */

    while ((DMA2D->ISR & (DMA2D_FLAG_TC)) == 0)               /* 等待传输完成 */
    {
        timeout++;

        if (timeout > 0X1FFFFF)break;                         /* 超时退出 */
    }

    DMA2D->IFCR |= DMA2D_FLAG_TC;                             /* 清除传输完成标志 */
}

/**
 * @brief       在指定区域内填充指定颜色数组, 通过 DMA2D 加速
 * @note        此函数仅支持 uint16_t (RGB565 格式) 的颜色数组.
 *              (sx,sy),(ex,ey): 矩形对角坐标, 区域大小为: (ex - sx + 1) * (ey - sy + 1)
 *              注意: sx,ex 不能大于 lcddev.width - 1; sy,ey 不能大于 lcddev.height - 1
 * @param       sx,sy       : 起始坐标
 * @param       ex,ey       : 结束坐标
 * @param       color       : 填充颜色数组首地址
 * @retval      无
 */
void ltdc_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color)
{
    uint32_t psx, psy, pex, pey;   /* 以 LCD 面板为基准坐标系, 会根据屏幕方向变化 */
    uint32_t timeout = 0;
    uint16_t offline;
    uint32_t addr;

    /* 坐标系转换 */
    if (lcdltdc.dir)               /* 横屏 */
    {
        psx = sx;
        psy = sy;
        pex = ex;
        pey = ey;
    }
    else                           /* 竖屏 */
    {
        psx = sy;
        psy = lcdltdc.pheight - ex - 1;
        pex = ey;
        pey = lcdltdc.pheight - sx - 1;
    }

    offline = lcdltdc.pwidth - (pex - psx + 1);   /* 行偏移: 当前行最后一个像素到下一行第一个像素之间的像素数目 */
    addr = ((uint32_t)g_ltdc_framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * psy + psx));

    __HAL_RCC_DMA2D_CLK_ENABLE();                             /* 使能 DMA2D 时钟 */

    DMA2D->CR &= ~(DMA2D_CR_START);                           /* 先停止 DMA2D */
    DMA2D->CR = DMA2D_M2M;                                    /* 存储器到存储器模式 */
    DMA2D->FGPFCCR = LTDC_PIXFORMAT;                          /* 设置前景层颜色格式 */
    DMA2D->FGOR = 0;                                          /* 前景层行偏移为 0 */
    DMA2D->OOR = offline;                                     /* 输出层行偏移 */

    DMA2D->FGMAR = (uint32_t)color;                           /* 源地址 */
    DMA2D->OMAR = addr;                                       /* 输出存储器地址 */
    DMA2D->NLR = (pey - psy + 1) | ((pex - psx + 1) << 16);   /* 设定行列寄存器 */
    DMA2D->CR |= DMA2D_CR_START;                              /* 启动 DMA2D */

    while((DMA2D->ISR & (DMA2D_FLAG_TC)) == 0)                /* 等待传输完成 */
    {
        timeout++;

        if (timeout > 0X1FFFFF)break;                         /* 超时退出 */
    }

    DMA2D->IFCR |= DMA2D_FLAG_TC;                             /* 清除传输完成标志 */
}

/**
 * @brief       LTDC 清屏
 * @param       color       : 颜色值
 * @retval      无
 */
void ltdc_clear(uint32_t color)
{
    ltdc_fill(0, 0, lcdltdc.width - 1, lcdltdc.height - 1, color);
}

/**
 * @brief       LTDC 时钟 (Fdclk) 设置函数
 * @param       pll3n     : PLL3 VCO 倍频系数 (PLL 倍频), 取值范围: 4~512
 * @param       pll3m     : PLL3 预分频系数 (进 PLL 之前的分频), 取值范围: 1~63
 * @param       pll3r     : PLL3 的 r 分频系数 (PLL 之后的分频), 取值范围: 1~128
 *
 * @note        Fvco = Fs * (pll3n / pll3m);
 *              Fr = Fvco / pll3r = Fs * (pll3n / (pll3m * pll3r));
 *              Fdclk = Fr;
 *              其中:
 *              Fvco: VCO 频率
 *              Fr: PLL3 的 r 分频输出时钟频率
 *              Fs: PLL3 输入时钟频率, 来源于 HSI, CSI, HSE 等
 *
 *              例: 外部晶振为 25M, pllm = 25 时, Fs = 25MHz. pllm 分频后频率为 1MHz.
 *              假如: 要得到 33M 的 LTDC 时钟, 参数设为: pll3n = 300, pllm = 25, pll3r = 9
 *              Fdclk = ((25 / 25) * 300) / 9 = 33 MHz
 * @retval      0: 成功; 1: 失败
 */
uint8_t ltdc_clk_set(uint32_t pll3n, uint32_t pll3m, uint32_t pll3r)
{
    RCC_PeriphCLKInitTypeDef periphclk_initure;

    /* LTDC 输出像素时钟，需要根据自己使用的 LCD 数据手册来设置 */
    periphclk_initure.PeriphClockSelection = RCC_PERIPHCLK_LTDC;     /* LTDC 时钟 */
    periphclk_initure.PLL3.PLL3M = pll3m;
    periphclk_initure.PLL3.PLL3N = pll3n;
    periphclk_initure.PLL3.PLL3P = 2;
    periphclk_initure.PLL3.PLL3Q = 2;
    periphclk_initure.PLL3.PLL3R = pll3r;

    if (HAL_RCCEx_PeriphCLKConfig(&periphclk_initure) == HAL_OK)     /* 配置像素时钟 */
    {
        return 0;                                                    /* 成功 */
    }
    else
    {
        return 1;                                                    /* 失败 */
    }
}

/**
 * @brief       LTDC 层窗口设置, 以 LCD 面板坐标系为基准
 * @note        此函数必须在 ltdc_layer_parameter_config 之后调用. 如果设置的窗口值超过了屏幕
 *              尺寸, GRAM 的操作 (读/写点函数) 也要根据窗口的宽高进行修改, 否则会导致显示错乱
 * @param       layerx      : 0=第一层; 1=第二层
 * @param       sx, sy      : 起始坐标
 * @param       width,height: 宽度和高度
 * @retval      无
 */
void ltdc_layer_window_config(uint8_t layerx, uint16_t sx, uint16_t sy, uint16_t width, uint16_t height)
{
    HAL_LTDC_SetWindowPosition(&g_ltdc_handle, sx, sy, layerx);     /* 设置窗口位置 */
    HAL_LTDC_SetWindowSize(&g_ltdc_handle, width, height, layerx);  /* 设置窗口大小 */

    if (lcdltdc.pheight == 1280 && layerx == 0)
    {
        LTDC_Layer1->CFBLR = (width * 4 << 16) | (width * 4 + 7);   /* 帧缓冲区行长度及行间隔设置 (以字节为单位) */
    }
}

/**
 * @brief       LTDC 层参数配置
 * @note        此函数必须在 ltdc_layer_window_config 之前调用
 * @param       layerx      : 0=第一层; 1=第二层
 * @param       bufaddr     : 层颜色帧缓冲区起始地址
 * @param       pixformat   : 层像素格式. 0=ARGB8888; 1=RGB888; 2=RGB565; 3=ARGB1555; 4=ARGB4444; 5=L8; 6=AL44; 7=AL88
 * @param       alpha       : 层恒定 Alpha 值, 0=全透明; 255=不透明
 * @param       alpha0      : 默认颜色 Alpha 值, 0=全透明; 255=不透明
 * @param       bfac1       : 混合系数 1, 4(100)=恒定 Alpha; 6(101)=像素 Alpha*恒定 Alpha
 * @param       bfac2       : 混合系数 2, 5(101)=恒定 Alpha; 7(111)=像素 Alpha*恒定 Alpha
 * @param       bkcolor     : 层默认颜色, 32 位, 低 24 位有效, RGB888 格式
 * @retval      无
 */
void ltdc_layer_parameter_config(uint8_t layerx, uint32_t bufaddr, uint8_t pixformat, uint8_t alpha, uint8_t alpha0, uint8_t bfac1, uint8_t bfac2, uint32_t bkcolor)
{
    LTDC_LayerCfgTypeDef playercfg;

    playercfg.WindowX0 = 0;                                            /* 窗口起始 X 坐标 */
    playercfg.WindowY0 = 0;                                            /* 窗口起始 Y 坐标 */
    playercfg.WindowX1 = lcdltdc.pwidth;                               /* 窗口终止 X 坐标 */
    playercfg.WindowY1 = lcdltdc.pheight;                              /* 窗口终止 Y 坐标 */
    playercfg.PixelFormat = pixformat;                                 /* 设置层像素格式 */
    playercfg.Alpha = alpha;                                           /* 设置层恒定 Alpha 值, 0~255, 硬件 255 级, 255 为完全不透明 */
    playercfg.Alpha0 = alpha0;                                         /* 设置默认颜色 Alpha 值 */
    playercfg.BlendingFactor1 = (uint32_t)bfac1 << 8;                  /* 设置混合系数 1 */
    playercfg.BlendingFactor2 = (uint32_t)bfac2;                       /* 设置混合系数 2 */
    playercfg.FBStartAdress = bufaddr;                                 /* 设置层颜色帧缓冲区起始地址 */
    playercfg.ImageWidth = lcdltdc.pwidth;                             /* 设置层颜色帧缓冲区的宽度 */
    playercfg.ImageHeight = lcdltdc.pheight;                           /* 设置层颜色帧缓冲区的高度 */
    playercfg.Backcolor.Red = (uint8_t)(bkcolor & 0X00FF0000) >> 16;   /* 设置背景颜色红色分量 */
    playercfg.Backcolor.Green = (uint8_t)(bkcolor & 0X0000FF00) >> 8;  /* 设置背景颜色绿色分量 */
    playercfg.Backcolor.Blue = (uint8_t)bkcolor & 0X000000FF;          /* 设置背景颜色蓝色分量 */
    HAL_LTDC_ConfigLayer(&g_ltdc_handle, &playercfg, layerx);          /* 配置选中的层 */
}

/**
 * @brief       LTDC 读取面板 ID (通过 RGB 线最高位识别)
 * @note        根据 LCD RGB 线的高三位 (R7, G7, B7) 识别面板 ID
 *              PG6 = R7(M0); PI2 = G7(M1); PI7 = B7(M2);
 *              M2:M1:M0
 *              0 :0 :0     4.3 寸 480*272  RGB 屏, ID = 0X4342
 *              0 :0 :1     7   寸 800*480  RGB 屏, ID = 0X7084
 *              0 :1 :0     7   寸 1024*600 RGB 屏, ID = 0X7016
 *              0 :1 :1     5.5 寸 720*1280 RGB 屏, ID = 0X5571
 *              1 :0 :0     4.3 寸 800*480  RGB 屏, ID = 0X4384
 *              1 :0 :1     10.1寸 1280*800 RGB 屏, ID = 0X1018
 * @param       无
 * @retval      0: 非法; 其他: LCD ID
 */
uint16_t ltdc_panelid_read(void)
{
    uint8_t idx = 0;

    GPIO_InitTypeDef gpio_init_struct;

    __HAL_RCC_GPIOG_CLK_ENABLE();                              /* 使能 GPIOG 时钟 */
    __HAL_RCC_GPIOI_CLK_ENABLE();                              /* 使能 GPIOI 时钟 */

    gpio_init_struct.Pin = GPIO_PIN_6;                         /* R7 引脚 PG6 */
    gpio_init_struct.Mode = GPIO_MODE_INPUT;                   /* 输入 */
    gpio_init_struct.Pull = GPIO_PULLUP;                       /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;        /* 高速 */
    HAL_GPIO_Init(GPIOG, &gpio_init_struct);                   /* 初始化 PG6 */

    gpio_init_struct.Pin = GPIO_PIN_2 | GPIO_PIN_7;            /* G7, B7 引脚 PI2,7 */
    HAL_GPIO_Init(GPIOI, &gpio_init_struct);                   /* 初始化 PI2,7 */

    delay_us(10);
    idx  = (uint8_t)HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_6);       /* 读取 M0 */
    idx |= (uint8_t)HAL_GPIO_ReadPin(GPIOI, GPIO_PIN_2) << 1;  /* 读取 M1 */
    idx |= (uint8_t)HAL_GPIO_ReadPin(GPIOI, GPIO_PIN_7) << 2;  /* 读取 M2 */

    switch (idx)
    {
        case 0 :
            return 0X4342;                    /* 4.3 寸屏, 480*272 分辨率 */

        case 1 :
            return 0X7084;                    /* 7 寸屏, 800*480 分辨率 */

        case 2 :
            return 0X7016;                    /* 7 寸屏, 1024*600 分辨率 */

        case 3 :
            return 0X5571;                    /* 5.5 寸屏, 720*1280 分辨率 */

        case 4 :
            return 0X4384;                    /* 4.3 寸屏, 800*480 分辨率 */

        case 5 :
            return 0X1018;                    /* 10.1 寸屏, 1280*800 分辨率 */

        default :
            return 0;
    }
}

/**
 * @brief       LTDC 初始化函数
 * @param       无
 * @retval      无
 */
void ltdc_init(void)
{
    uint16_t lcdid = 0;

    lcdid = ltdc_panelid_read();    /* 读取 LCD 面板 ID */

    if (lcdid == 0X5571)
    {
        /* SPI 面板 (未使用) */
    }

#if RGB_80_8001280
    lcdid = 0X8081;
#endif

    if (lcdid == 0X4342)            /* 4.3 寸 480*272 */
    {
        lcdltdc.pwidth = 480;       /* 面板宽度, 单位: 像素 */
        lcdltdc.pheight = 272;      /* 面板高度, 单位: 像素 */
        lcdltdc.hsw = 1;            /* 水平同步宽度 */
        lcdltdc.hbp = 40;           /* 水平后廊 */
        lcdltdc.hfp = 5;            /* 水平前廊 */
        lcdltdc.vsw = 1;            /* 垂直同步宽度 */
        lcdltdc.vbp = 8;            /* 垂直后廊 */
        lcdltdc.vfp = 8;            /* 垂直前廊 */
        ltdc_clk_set(300, 25, 33);  /* 设置像素时钟 9MHz */
    }
    else if (lcdid == 0X7084)       /* 7 寸 800*480 */
    {
        lcdltdc.pwidth = 800;
        lcdltdc.pheight = 480;
        lcdltdc.hsw = 1;
        lcdltdc.hbp = 46;
        lcdltdc.hfp = 210;
        lcdltdc.vsw = 1;
        lcdltdc.vbp = 23;
        lcdltdc.vfp = 22;
        ltdc_clk_set(300, 25, 9);   /* 设置像素时钟 33MHz */
    }
    else if (lcdid == 0X7016)       /* 7 寸 1024*600 */
    {
        lcdltdc.pwidth = 1024;
        lcdltdc.pheight = 600;
        lcdltdc.hsw = 20;
        lcdltdc.hbp = 140;
        lcdltdc.hfp = 160;
        lcdltdc.vsw = 3;
        lcdltdc.vbp = 20;
        lcdltdc.vfp = 12;
        ltdc_clk_set(300, 25, 6);   /* 设置像素时钟 50MHz */
    }
    else if (lcdid == 0X5571)       /* 5.5 寸 720*1280 */
    {
        lcdltdc.pwidth = 720;
        lcdltdc.pheight = 1280;
        lcdltdc.hsw = 10;
        lcdltdc.hbp = 36;
        lcdltdc.hfp = 46;
        lcdltdc.vsw = 5;
        lcdltdc.vbp = 5;
        lcdltdc.vfp = 16;
        ltdc_clk_set(330, 25, 6);   /* 设置像素时钟 55MHz */
    }
    else if (lcdid == 0X4384)       /* 4.3 寸 800*480 */
    {
        lcdltdc.pwidth = 800;
        lcdltdc.pheight = 480;
        lcdltdc.hsw = 48;
        lcdltdc.hbp = 88;
        lcdltdc.hfp = 40;
        lcdltdc.vsw = 3;
        lcdltdc.vbp = 32;
        lcdltdc.vfp = 13;
        ltdc_clk_set(300, 25, 9);   /* 设置像素时钟 33MHz */
    }
    else if (lcdid == 0X8081)       /* 8 寸 800*1280 RGB 屏 */
    {
        lcdltdc.pwidth = 800;
        lcdltdc.pheight = 1280;
        lcdltdc.hsw = 5;
        lcdltdc.hbp = 20;
        lcdltdc.hfp = 40;
        lcdltdc.vsw = 3;
        lcdltdc.vbp = 20;
        lcdltdc.vfp = 30;
        ltdc_clk_set(300, 25, 5);   /* 设置像素时钟 60MHz */
    }
    else if (lcdid == 0X1018)       /* 10.1 寸 1280*800 RGB 屏 */
    {
        lcdltdc.pwidth = 1280;
        lcdltdc.pheight = 800;
        lcdltdc.hsw = 10;
        lcdltdc.hbp = 140;
        lcdltdc.hfp = 10;
        lcdltdc.vsw = 3;
        lcdltdc.vbp = 10;
        lcdltdc.vfp = 10;
        ltdc_clk_set(300, 25, 5);   /* 设置像素时钟 60MHz */
    }

    lcddev.width = lcdltdc.pwidth;      /* 设置 lcddev 的宽度参数 */
    lcddev.height = lcdltdc.pheight;    /* 设置 lcddev 的高度参数 */
    lcdltdc.pixformat = LTDC_PIXFORMAT; /* 颜色像素格式 */

#if LTDC_PIXFORMAT == LTDC_PIXFORMAT_ARGB8888
    g_ltdc_framebuf[0] = (uint32_t *)&ltdc_lcd_framebuf;
    lcdltdc.pixsize = 4;    /* 每个像素占 4 个字节 */
#elif LTDC_PIXFORMAT == LTDC_PIXFORMAT_RGB888
    g_ltdc_framebuf[0] = (uint32_t *)&ltdc_lcd_framebuf;
    lcdltdc.pixsize = 3;    /* 每个像素占 3 个字节 */
#else
    g_ltdc_framebuf[0] = (uint32_t *)&ltdc_lcd_framebuf;
    //g_ltdc_framebuf[1] = (uint32_t*)&ltdc_lcd_framebuf1;
    lcdltdc.pixsize = 2;    /* 每个像素占 2 个字节 */
#endif

    /* LTDC 配置 */
    g_ltdc_handle.Instance = LTDC;

    if (lcdid == 0X8081)
    {
        g_ltdc_handle.Init.HSPolarity = LTDC_HSPOLARITY_AH;     /* 水平同步极性: 高电平有效 */
    }
    else
    {
        g_ltdc_handle.Init.HSPolarity = LTDC_HSPOLARITY_AL;     /* 水平同步极性: 低电平有效 */
    }

    g_ltdc_handle.Init.VSPolarity = LTDC_VSPOLARITY_AL;         /* 垂直同步极性: 低电平有效 */
    g_ltdc_handle.Init.DEPolarity = LTDC_DEPOLARITY_AL;         /* 数据使能极性: 低电平有效 */
    g_ltdc_handle.State = HAL_LTDC_STATE_RESET;

    if (lcdid == 0X1018 || lcdid == 0X8081)
    {
        g_ltdc_handle.Init.PCPolarity = LTDC_PCPOLARITY_IIPC;   /* 像素时钟极性: 高电平有效 */
    }
    else
    {
        g_ltdc_handle.Init.PCPolarity = LTDC_PCPOLARITY_IPC;    /* 像素时钟极性: 低电平有效 */
    }

    g_ltdc_handle.Init.HorizontalSync = lcdltdc.hsw - 1;                                            /* 水平同步宽度 */
    g_ltdc_handle.Init.VerticalSync = lcdltdc.vsw - 1;                                              /* 垂直同步高度 */
    g_ltdc_handle.Init.AccumulatedHBP = lcdltdc.hsw + lcdltdc.hbp - 1;                              /* 累计水平像素宽度 */
    g_ltdc_handle.Init.AccumulatedVBP = lcdltdc.vsw + lcdltdc.vbp - 1;                              /* 累计垂直像素高度 */
    g_ltdc_handle.Init.AccumulatedActiveW = lcdltdc.hsw + lcdltdc.hbp + lcdltdc.pwidth - 1;         /* 累计有效宽度 */
    g_ltdc_handle.Init.AccumulatedActiveH = lcdltdc.vsw + lcdltdc.vbp + lcdltdc.pheight - 1;        /* 累计有效高度 */
    g_ltdc_handle.Init.TotalWidth = lcdltdc.hsw + lcdltdc.hbp + lcdltdc.pwidth + lcdltdc.hfp - 1;   /* 总宽度 */
    g_ltdc_handle.Init.TotalHeigh = lcdltdc.vsw + lcdltdc.vbp + lcdltdc.pheight + lcdltdc.vfp - 1;  /* 总高度 */
    g_ltdc_handle.Init.Backcolor.Red = 0;                                                           /* 背景色红色分量 */
    g_ltdc_handle.Init.Backcolor.Green = 0;                                                         /* 背景色绿色分量 */
    g_ltdc_handle.Init.Backcolor.Blue = 0;                                                          /* 背景色蓝色分量 */
    HAL_LTDC_Init(&g_ltdc_handle);

    /* 配置第 1 层 */
    ltdc_layer_parameter_config(0, (uint32_t)g_ltdc_framebuf[0], LTDC_PIXFORMAT, 255, 0, 6, 7, 0X000000);   /* 第 1 层参数 */
    ltdc_layer_window_config(0, 0, 0, lcdltdc.pwidth, lcdltdc.pheight);                                     /* 层窗口设置, 以 LCD 面板坐标系为基准 */

    //ltdc_layer_parameter_config(1, (uint32_t)g_ltdc_framebuf[1], LTDC_PIXFORMAT, 127, 0, 6, 7, 0X000000); /* 第 2 层参数 */
    //ltdc_layer_window_config(1, 0, 0, lcdltdc.pwidth, lcdltdc.pheight);                                   /* 层窗口设置 */

    ltdc_display_dir(1);                   /* 默认横屏 (lcd_init 中还会再次调用) */
    ltdc_select_layer(0);                  /* 选择第 1 层 */

    if (lcdid != 0X5571)                   /* 5571 已经通过 SPI 初始化 */
    {
        /* LTDC LCD 复位 */
        LTDC_RST(1);
        delay_ms(10);
        LTDC_RST(0);
        delay_ms(50);
        LTDC_RST(1);
        delay_ms(200);
    }

    LTDC_BL(1);                            /* 开启背光 */
    ltdc_clear(0XFFFFFFFF);                /* 清屏为白色 */
}

/**
 * @brief       LTDC 底层 IO 初始化 (时钟使能, GPIO 配置)
 * @note        此函数会被 HAL_LTDC_Init() 调用
 * @param       hltdc: LTDC 句柄
 * @retval      无
 */
void HAL_LTDC_MspInit(LTDC_HandleTypeDef *hltdc)
{
    GPIO_InitTypeDef gpio_init_struct;

    __HAL_RCC_LTDC_CLK_ENABLE();       /* 使能 LTDC 时钟 */
    __HAL_RCC_DMA2D_CLK_ENABLE();      /* 使能 DMA2D 时钟 */

    /* LTDC 信号线控制引脚: LTDC_DE(PF10), LTDC_VSYNC(PI9), LTDC_HSYNC(PI10), LTDC_CLK(PG7) */
    /* LTDC 数据线: LTDC_R7(PG6) ~ LTDC_R0(PG13), LTDC_G7(PI2) ~ LTDC_G0(PE5), LTDC_B7(PI7) ~ LTDC_B0(PG14) */

    /* 初始化 LTDC 信号线控制引脚 */
    LTDC_BL_GPIO_CLK_ENABLE();         /* LTDC_BL 引脚时钟使能 */
    LTDC_RST_GPIO_CLK_ENABLE();        /* LTDC_RST 引脚时钟使能 */
    LTDC_DE_GPIO_CLK_ENABLE();         /* LTDC_DE 引脚时钟使能 */
    LTDC_VSYNC_GPIO_CLK_ENABLE();      /* LTDC_VSYNC 引脚时钟使能 */
    LTDC_HSYNC_GPIO_CLK_ENABLE();      /* LTDC_HSYNC 引脚时钟使能 */
    LTDC_CLK_GPIO_CLK_ENABLE();        /* LTDC_CLK 引脚时钟使能 */

    gpio_init_struct.Pin = LTDC_BL_GPIO_PIN;                /* 背光控制引脚 */
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;            /* 推挽输出 */
    gpio_init_struct.Pull = GPIO_PULLUP;                    /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;     /* 高速 */
    HAL_GPIO_Init(LTDC_BL_GPIO_PORT, &gpio_init_struct);    /* 初始化 LTDC_BL */

    gpio_init_struct.Pin = LTDC_RST_GPIO_PIN;               /* 复位引脚 */
    HAL_GPIO_Init(LTDC_RST_GPIO_PORT, &gpio_init_struct);   /* 初始化 LTDC_RST */

    gpio_init_struct.Pin = LTDC_DE_GPIO_PIN;                /* LTDC_DE 引脚 */
    gpio_init_struct.Mode = GPIO_MODE_AF_PP;                /* 复用推挽输出 */
    gpio_init_struct.Pull = GPIO_NOPULL;                    /* 无上下拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;     /* 高速 */
    gpio_init_struct.Alternate = GPIO_AF14_LTDC;            /* 复用为 LTDC */
    HAL_GPIO_Init(LTDC_DE_GPIO_PORT, &gpio_init_struct);    /* 初始化 LTDC_DE */

    gpio_init_struct.Pin = LTDC_VSYNC_GPIO_PIN;             /* LTDC_VSYNC 引脚 */
    HAL_GPIO_Init(LTDC_VSYNC_GPIO_PORT, &gpio_init_struct); /* 初始化 LTDC_VSYNC */

    gpio_init_struct.Pin = LTDC_HSYNC_GPIO_PIN;             /* LTDC_HSYNC 引脚 */
    HAL_GPIO_Init(LTDC_HSYNC_GPIO_PORT, &gpio_init_struct); /* 初始化 LTDC_HSYNC */

    gpio_init_struct.Pin = LTDC_CLK_GPIO_PIN;               /* LTDC_CLK 引脚 */
    HAL_GPIO_Init(LTDC_CLK_GPIO_PORT, &gpio_init_struct);   /* 初始化 LTDC_CLK */

    /* 初始化 LTDC 数据线引脚 */
    __HAL_RCC_GPIOA_CLK_ENABLE();                /* 使能 GPIOA 时钟 */
    __HAL_RCC_GPIOD_CLK_ENABLE();                /* 使能 GPIOD 时钟 */
    __HAL_RCC_GPIOE_CLK_ENABLE();                /* 使能 GPIOE 时钟 */
    __HAL_RCC_GPIOG_CLK_ENABLE();                /* 使能 GPIOG 时钟 */
    __HAL_RCC_GPIOH_CLK_ENABLE();                /* 使能 GPIOH 时钟 */
    __HAL_RCC_GPIOI_CLK_ENABLE();                /* 使能 GPIOI 时钟 */

    /* 初始化 PA8 (B3) */
    gpio_init_struct.Pin = GPIO_PIN_8;
    gpio_init_struct.Alternate = GPIO_AF13_LTDC; /* 复用为 LTDC */
    HAL_GPIO_Init(GPIOA, &gpio_init_struct);

    /* 初始化 PA2 (R1) */
    gpio_init_struct.Pin = GPIO_PIN_2;
    gpio_init_struct.Alternate = GPIO_AF14_LTDC; /* 复用为 LTDC */
    HAL_GPIO_Init(GPIOA, &gpio_init_struct);

    /* 初始化 PD6 (B2) */
    gpio_init_struct.Pin = GPIO_PIN_6;
    HAL_GPIO_Init(GPIOD, &gpio_init_struct);

    /* 初始化 PE5,6 (G0, G1) */
    gpio_init_struct.Pin = GPIO_PIN_5 | GPIO_PIN_6;
    HAL_GPIO_Init(GPIOE, &gpio_init_struct);

    /* 初始化 PG6,12,13,14 (R7, B1, R0, B0) */
    gpio_init_struct.Pin = GPIO_PIN_6 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14;
    HAL_GPIO_Init(GPIOG, &gpio_init_struct);

    /* 初始化 PH8~15 (R2~R6, G3, G4) */
    gpio_init_struct.Pin = GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | \
                     GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOH, &gpio_init_struct);

    /* 初始化 PI0,1,2,4,5,6,7 (G5, G6, G7, B4, B5, B6, B7) */
    gpio_init_struct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_4 | GPIO_PIN_5 | \
                     GPIO_PIN_6 | GPIO_PIN_7;
    HAL_GPIO_Init(GPIOI, &gpio_init_struct);
}
