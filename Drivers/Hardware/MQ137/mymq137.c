/**
 * @file        mymq137.c
 * @brief       MQ137 氨气传感器驱动
 *              AO=PA5 (ADC1_INP5, 12-bit), DO=PA7 (GPIO 阈值报警)
 *
 *              预热约 60s 后读数稳定.
 *              电压→ppm 近似映射: 0.5V≈0ppm, 3.0V≈100ppm
 */
#include "mymq137.h"

static ADC_HandleTypeDef hadc1;

/* ---- ADC1 初始化 (PA5, 单通道, 软件触发) ---- */
void MQ137_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_ADC12_CLK_ENABLE();

    /* PA5 = ADC1_INP5, 模拟输入, 下拉防止浮空 */
    GPIO_InitTypeDef g = {0};
    g.Pin   = GPIO_PIN_5;
    g.Mode  = GPIO_MODE_ANALOG;
    g.Pull  = GPIO_PULLDOWN;
    HAL_GPIO_Init(GPIOA, &g);

    /* PA7 = DO (数字输出, 阈值报警) */
    g.Pin   = GPIO_PIN_7;
    g.Mode  = GPIO_MODE_INPUT;
    g.Pull  = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &g);

    /* ADC1 配置 */
    hadc1.Instance                   = ADC1;
    hadc1.Init.ClockPrescaler        = ADC_CLOCK_ASYNC_DIV4;   /* 120/4=30MHz */
    hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode          = ADC_SCAN_DISABLE;
    hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
    hadc1.Init.LowPowerAutoWait      = DISABLE;
    hadc1.Init.ContinuousConvMode    = DISABLE;
    hadc1.Init.NbrOfConversion       = 1;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;
    hadc1.Init.Overrun               = ADC_OVR_DATA_PRESERVED;
    hadc1.Init.LeftBitShift          = ADC_LEFTBITSHIFT_NONE;
    hadc1.Init.OversamplingMode      = DISABLE;
    HAL_ADC_Init(&hadc1);

    /* 校准 ADC */
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);
}

/* ---- 单次 ADC 读取 (PA5) ---- */
static uint32_t MQ137_ReadADC(void)
{
    ADC_ChannelConfTypeDef ch = {0};
    ch.Channel      = ADC_CHANNEL_5;        /* PA5 = ADC1_INP5 */
    ch.Rank         = ADC_REGULAR_RANK_1;
    ch.SamplingTime = ADC_SAMPLETIME_64CYCLES_5;
    ch.SingleDiff   = ADC_SINGLE_ENDED;
    ch.OffsetNumber = ADC_OFFSET_NONE;
    HAL_ADC_ConfigChannel(&hadc1, &ch);

    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 100) != HAL_OK) {
        HAL_ADC_Stop(&hadc1);
        return 0;
    }
    uint32_t raw = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    return raw;
}

/* ---- 读取氨气浓度 (ppm) ---- */
int MQ137_ReadPPM(void)
{
    uint32_t raw = MQ137_ReadADC();

    /* 电压 = raw * 3.3 / 4096 */
    float v = (float)raw * 3.3f / 4096.0f;

    /* 近似映射: 0.5V 以下 ≈ 0ppm, 之后每 0.025V ≈ 1ppm (0.5~3.0V → 0~100ppm) */
    if (v < 0.5f) return 0;
    int ppm = (int)((v - 0.5f) * 40.0f);
    return ppm > 100 ? 100 : ppm;
}
