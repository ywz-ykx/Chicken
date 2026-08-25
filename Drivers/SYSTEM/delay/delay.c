/**
 * @file        delay.c
 * @version     V1.1
 * @brief       SysTick-based delay functions (microsecond and millisecond)
 *              Provides delay_init, delay_us, and delay_ms.
 */

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"


static uint32_t g_fac_us = 0;       /* us delay multiplier */

/* If SYS_SUPPORT_OS is defined, OS support is needed */
#if SYS_SUPPORT_OS

/* Include OS header (for uCOS) */
#include "os.h"

/* g_fac_ms: ms delay multiplier, used for OS-aware sleeping */
static uint16_t g_fac_ms = 0;

/*
 *  When delay_us/delay_ms need OS support, the following macros and functions
 *  must be defined for the specific OS:
 *      delay_osrunning    : Indicates whether the OS is currently running
 *      delay_ostickspersec: OS tick rate (ticks per second)
 *      delay_osintnesting : OS interrupt nesting level
 *  And three functions:
 *      delay_osschedlock  : Lock the OS scheduler to prevent context switching
 *      delay_osschedunlock: Unlock the OS scheduler
 *      delay_ostimedly    : OS-based delay function
 *
 *  This implementation supports UCOSII. For other OS, refer to the porting guide.
 */

/* UCOSII support */
#define delay_osrunning     OSRunning           /* OS running flag: 0=not running, 1=running */
#define delay_ostickspersec OS_TICKS_PER_SEC    /* OS ticks per second */
#define delay_osintnesting  OSIntNesting        /* Interrupt nesting level */


/**
 * @brief     Lock scheduler during us-level delay (prevent task switching)
 * @param     None
 * @retval    None
 */
void delay_osschedlock(void)
{
    OSSchedLock();                      /* UCOSII: prevent scheduling during us delay */
}

/**
 * @brief     Unlock scheduler after us-level delay
 * @param     None
 * @retval    None
 */
void delay_osschedunlock(void)
{
    OSSchedUnlock();                    /* UCOSII: restore scheduling */
}

/**
 * @brief     OS-based delay, yields CPU to other tasks
 * @param     ticks: Number of OS ticks to delay
 * @retval    None
 */
void delay_ostimedly(uint32_t ticks)
{
    OSTimeDly(ticks);                   /* UCOSII delay */
}

/**
 * @brief     SysTick interrupt handler, used when OS is enabled
 * @param     None
 * @retval    None
 */
void SysTick_Handler(void)
{
    if (delay_osrunning == OS_TRUE)     /* OS is running, execute OS scheduling */
    {
        OS_CPU_SysTickHandler();        /* Call uC/OS-II SysTick handler */
    }

    HAL_IncTick();
}

#endif

/**
 * @brief     Initialize delay function
 * @param     sysclk: System clock frequency (CPU frequency / HCLK), in MHz
 * @retval    None
 */
void delay_init(uint16_t sysclk)
{
#if SYS_SUPPORT_OS                                /* If OS support is required */
    uint32_t reload;
#endif
    g_fac_us = sysclk;                            /* 1us multiplier (regardless of OS) */
#if SYS_SUPPORT_OS                                /* If OS support is required */
    reload = sysclk;                              /* Counts per second, in MHz */
    reload *= 1000000 / delay_ostickspersec;      /* Calculate reload value for OS tick rate.
                                                   * reload is 24-bit, max: 16777216
                                                   */
    g_fac_ms = 1000 / delay_ostickspersec;        /* Minimum OS delay unit in ms */
    SysTick->CTRL |= 1 << 1;                      /* Enable SYSTICK interrupt */
    SysTick->LOAD = reload;                       /* Interrupt every 1/delay_ostickspersec seconds */
    SysTick->CTRL |= 1 << 0;                      /* Enable SysTick */
#endif
}

/**
 * @brief     Microsecond delay
 * @note      Uses SysTick counter capture for precise timing, regardless of OS.
 * @param     nus: Delay in microseconds
 * @note      nus range: 0 ~ (2^32 / g_fac_us) (g_fac_us is typically system clock freq)
 * @retval    None
 */
void delay_us(uint32_t nus)
{
    uint32_t ticks;
    uint32_t told, tnow, tcnt = 0;
    uint32_t reload = SysTick->LOAD;        /* LOAD value */
    ticks = nus * g_fac_us;                 /* Required tick count */

#if SYS_SUPPORT_OS                          /* If OS support is required */
    delay_osschedlock();                    /* Lock scheduler to prevent preemption during us delay */
#endif

    told = SysTick->VAL;                    /* Initial counter value */

    while (1)
    {
        tnow = SysTick->VAL;

        if (tnow != told)
        {
            if (tnow < told)
            {
                tcnt += told - tnow;        /* Note: SysTick is a down-counter */
            }
            else
            {
                tcnt += reload - tnow + told;
            }

            told = tnow;

            if (tcnt >= ticks)
            {
                break;                      /* Delay complete */
            }
        }
    }

#if SYS_SUPPORT_OS                          /* If OS support is required */
    delay_osschedunlock();                  /* Restore scheduler */
#endif
}

/**
 * @brief     Millisecond delay
 * @param     nms: Delay in milliseconds (0 < nms <= (2^32 / g_fac_us / 1000))
 * @retval    None
 */
void delay_ms(uint16_t nms)
{
#if SYS_SUPPORT_OS  /* If OS support is required, use OS delay to yield CPU */
    if (delay_osrunning && delay_osintnesting == 0)     /* OS running and not in interrupt context */
    {
        if (nms >= g_fac_ms)                            /* Delay >= minimum OS tick period */
        {
            delay_ostimedly(nms / g_fac_ms);            /* OS delay (yields CPU) */
        }

        nms %= g_fac_ms;                                /* Remainder handled by busy-wait */
    }
#endif

    delay_us((uint32_t)(nms * 1000));                   /* Busy-wait for the remainder */
}

/**
 * @brief     HAL library delay callback
 * @note      HAL delay defaults to SysTick. Overriding this prevents HAL timeouts from hanging
 *             when SysTick interrupt is not configured.
 * @param     Delay: Delay in milliseconds
 * @retval    None
 */
void HAL_Delay(uint32_t Delay)
{
    delay_ms(Delay);
}
