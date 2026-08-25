/**
 * @file        sys.c
 * @version     V1.0
 * @brief       System initialization (clock configuration, interrupt management, GPIO setup)
 */

#include "./SYSTEM/sys/sys.h"


/**
 * @brief       Check if I-Cache is enabled
 * @param       None
 * @retval      0: disabled; 1: enabled
 */
uint8_t get_icahce_sta(void)
{
    uint8_t sta;
    sta = ((SCB->CCR)>>17) & 0X01;
    return sta;
}

/**
 * @brief       Check if D-Cache is enabled
 * @param       None
 * @retval      0: disabled; 1: enabled
 */
uint8_t get_dcahce_sta(void)
{
    uint8_t sta;
    sta = ((SCB->CCR)>>16) & 0X01;
    return sta;
}

/**
 * @brief       Set interrupt vector table offset address
 * @param       baseaddr: Base address
 * @param       offset: Offset value
 * @retval      None
 */
void sys_nvic_set_vector_table(uint32_t baseaddr, uint32_t offset)
{
    /* Set NVIC vector table offset register, VTOR bits [8:0] reserved */
    SCB->VTOR = baseaddr | (offset & (uint32_t)0xFFFFFE00);
}

/**
 * @brief       Execute WFI instruction (enter low-power state, wait for interrupt)
 * @param       None
 * @retval      None
 */
void sys_wfi_set(void)
{
    __ASM volatile("wfi");
}

/**
 * @brief       Disable all interrupts (except fault and NMI)
 * @param       None
 * @retval      None
 */
void sys_intx_disable(void)
{
    __ASM volatile("cpsid i");
}

/**
 * @brief       Enable all interrupts
 * @param       None
 * @retval      None
 */
void sys_intx_enable(void)
{
    __ASM volatile("cpsie i");
}

/**
 * @brief       Set stack top address
 * @param       addr: Stack top address
 * @retval      None
 */
void sys_msr_msp(uint32_t addr)
{
    __set_MSP(addr);         /* Set stack top address */
}

/**
 * @brief       Enable STM32H7 L1-Cache, force D-Cache write-through
 * @param       None
 * @retval      None
 */
void sys_cache_enable(void)
{
    SCB_EnableICache();      /* Enable I-Cache, defined in core_cm7.h */
    SCB_EnableDCache();      /* Enable D-Cache, defined in core_cm7.h */
    SCB->CACR |= 1 << 2;     /* Force D-Cache write-through to avoid potential issues */
}

/**
 * @brief       System clock configuration
 * @param       plln: PLL1 VCO multiplier, range: 4~512
 * @param       pllm: PLL1 pre-divider (before PLL), range: 1~63
 * @param       pllp: PLL1 p-divider (after PLL), used as system clock, range: 1~128 (must not be odd except 1)
 * @param       pllq: PLL1 q-divider (after PLL), range: 1~128
 * @note
 *              Fvco: VCO frequency
 *              Fsys: System clock frequency (PLL1 p-divider output)
 *              Fq:   PLL1 q-divider output frequency
 *              Fs:   PLL source frequency (HSI, CSI, or HSE)
 *
 *              Fvco = Fs * (plln / pllm)
 *              Fsys = Fvco / pllp = Fs * (plln / (pllm * pllp))
 *              Fq   = Fvco / pllq = Fs * (plln / (pllm * pllq))
 *
 *              External crystal: 25 MHz. Recommended: plln=192, pllm=5, pllp=2, pllq=4
 *              Result: Fvco = 25 * (192 / 5) = 960 MHz
 *                      Fsys = pll1_p_ck = 960 / 2 = 480 MHz
 *                      Fq   = pll1_q_ck = 960 / 4 = 240 MHz
 *
 *              H743 default clock domain settings:
 *              CPU clock (rcc_c_ck) = sys_d1cpre_ck = 480 MHz
 *              rcc_aclk = rcc_hclk3 = 240 MHz
 *              AHB1/2/3/4 (rcc_hclk1/2/3/4) = 240 MHz
 *              APB1/2/3/4 (rcc_pclk1/2/3/4) = 120 MHz
 *              pll2_p_ck = (25 / 25) * 440 / 2 = 220 MHz
 *              pll2_r_ck = FMC clock = (25 / 25) * 440 / 2 = 220 MHz
 * @retval      0: success; 1: failure
 */
uint8_t sys_stm32_clock_init(uint32_t plln, uint32_t pllm, uint32_t pllp, uint32_t pllq)
{
    HAL_StatusTypeDef ret = HAL_OK;
    RCC_ClkInitTypeDef rcc_clk_init_handle;
    RCC_OscInitTypeDef rcc_osc_init_handle;
    RCC_PeriphCLKInitTypeDef rcc_periph_clk_init;

    __HAL_RCC_SYSCFG_CLK_ENABLE();                                  /* Enable SYSCFG clock */
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);  /* Overdrive mode, scale0, 1.35V core, for 480MHz */

    while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}                  /* Wait for voltage regulator ready */

    /* Use HSE as PLL source, configure PLL1 and enable HSI48 clock */
    rcc_osc_init_handle.OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_HSI48;
    rcc_osc_init_handle.HSEState = RCC_HSE_ON;
    rcc_osc_init_handle.HSIState = RCC_HSI_OFF;
    rcc_osc_init_handle.CSIState = RCC_CSI_OFF;
    rcc_osc_init_handle.HSI48State = RCC_HSI48_ON;
    rcc_osc_init_handle.PLL.PLLState = RCC_PLL_ON;
    rcc_osc_init_handle.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    rcc_osc_init_handle.PLL.PLLN = plln;
    rcc_osc_init_handle.PLL.PLLM = pllm;
    rcc_osc_init_handle.PLL.PLLP = pllp;
    rcc_osc_init_handle.PLL.PLLQ = pllq;
    rcc_osc_init_handle.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
    rcc_osc_init_handle.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
    rcc_osc_init_handle.PLL.PLLFRACN = 0;
    ret = HAL_RCC_OscConfig(&rcc_osc_init_handle);

    if (ret != HAL_OK)
    {
        return 1;
    }

    /*
     *  Select PLL output as system clock
     *  RCC_CLOCKTYPE_SYSCLK: 480 MHz
     *  RCC_CLOCKTYPE_HCLK: 240 MHz (AHB1/2/3/4 bus)
     *  RCC_CLOCKTYPE_PCLK1: 120 MHz (APB1)
     *  RCC_CLOCKTYPE_PCLK2: 120 MHz (APB2)
     *  RCC_CLOCKTYPE_D1PCLK1: 120 MHz (APB3)
     *  RCC_CLOCKTYPE_D3PCLK1: 120 MHz (APB4)
     */
    rcc_clk_init_handle.ClockType = (RCC_CLOCKTYPE_SYSCLK \
                                    | RCC_CLOCKTYPE_HCLK \
                                    | RCC_CLOCKTYPE_PCLK1 \
                                    | RCC_CLOCKTYPE_PCLK2 \
                                    | RCC_CLOCKTYPE_D1PCLK1 \
                                    | RCC_CLOCKTYPE_D3PCLK1);

    rcc_clk_init_handle.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    rcc_clk_init_handle.SYSCLKDivider = RCC_SYSCLK_DIV1;
    rcc_clk_init_handle.AHBCLKDivider = RCC_HCLK_DIV2;
    rcc_clk_init_handle.APB1CLKDivider = RCC_APB1_DIV2;
    rcc_clk_init_handle.APB2CLKDivider = RCC_APB2_DIV2;
    rcc_clk_init_handle.APB3CLKDivider = RCC_APB3_DIV2;
    rcc_clk_init_handle.APB4CLKDivider = RCC_APB4_DIV2;
    ret = HAL_RCC_ClockConfig(&rcc_clk_init_handle, FLASH_LATENCY_4);

    if (ret != HAL_OK)
    {
        return 1;
    }

    /* Configure PLL2 R-divider output = 220 MHz, set FMC clock source to pll2_r_ck */
    rcc_periph_clk_init.PeriphClockSelection = RCC_PERIPHCLK_FMC;
    rcc_periph_clk_init.PLL2.PLL2M = 25;
    rcc_periph_clk_init.PLL2.PLL2N = 440;
    rcc_periph_clk_init.PLL2.PLL2P = 2;
    rcc_periph_clk_init.PLL2.PLL2R = 2;
    rcc_periph_clk_init.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_0;
    rcc_periph_clk_init.PLL2.PLL2VCOSEL = RCC_PLL2VCOWIDE;
    rcc_periph_clk_init.PLL2.PLL2FRACN = 0;
    rcc_periph_clk_init.FmcClockSelection = RCC_FMCCLKSOURCE_PLL2;
    ret = HAL_RCCEx_PeriphCLKConfig(&rcc_periph_clk_init);

    if (ret != HAL_OK)
    {
        return 1;
    }

    HAL_PWREx_EnableUSBVoltageDetector();   /* Enable USB voltage detector */
    __HAL_RCC_CSI_ENABLE() ;                /* Enable CSI clock for I/O compensation */
    __HAL_RCC_SYSCFG_CLK_ENABLE() ;         /* Enable SYSCFG clock */
    HAL_EnableCompensationCell();           /* Enable I/O compensation cell */
    return 0;
}

#ifdef  USE_FULL_ASSERT

/**
 * @brief       Assert failed handler - reports source file and line number
 * @param       file: Pointer to source file name
 * @param       line: Line number in source file
 * @retval      None
 */
void assert_failed(uint8_t *file, uint32_t line)
{
    while (1)
    {
    }
}

#endif
