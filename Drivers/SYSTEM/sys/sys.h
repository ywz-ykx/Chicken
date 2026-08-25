/**
 * @file        sys.h
 * @version     V1.0
 * @brief       System initialization (clock configuration, interrupt management, GPIO setup)
 */

#ifndef __SYS_H
#define __SYS_H

#include "stm32h7xx.h"
#include "core_cm7.h"
#include "stm32h7xx_hal.h"


/**
 * SYS_SUPPORT_OS: Select whether the system supports an OS
 * 0: no OS support
 * 1: OS support
 */
#define SYS_SUPPORT_OS         0

#define      ON      1
#define      OFF     0
#define      Write_Through()    do{ *(__IO uint32_t*)0XE000EF9C = 1UL << 2; }while(0)     /* Cache write-through mode */

/******************************************************************************************/

uint8_t get_icahce_sta(void);
uint8_t get_dcahce_sta(void);
void sys_nvic_set_vector_table(uint32_t baseaddr, uint32_t offset);                       /* Set interrupt vector offset */
void sys_cache_enable(void);                                                              /* Enable STM32H7 L1-Cache */
uint8_t sys_stm32_clock_init(uint32_t plln, uint32_t pllm, uint32_t pllp, uint32_t pllq); /* Configure system clock */

/* Inline functions */
void sys_wfi_set(void);              /* Execute WFI instruction */
void sys_intx_disable(void);         /* Disable all interrupts */
void sys_intx_enable(void);          /* Enable all interrupts */
void sys_msr_msp(uint32_t addr);     /* Set stack top address */

#endif
