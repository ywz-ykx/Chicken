/**
 * @file        usart.c
 * @version     V1.1
 * @brief       USART1 initialization and printf support
 */

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"


/* Include OS header if OS support is enabled */
#if SYS_SUPPORT_OS
#include "os.h"   /* OS support */
#endif

/******************************************************************************************/
/* The following code enables printf via USART1. Requires "Use MicroLIB" in MDK. */

#if 1
#if (__ARMCC_VERSION >= 6010050)            /* AC6 compiler */
__asm(".global __use_no_semihosting\n\t");  /* Disable semihosting */
__asm(".global __ARM_use_no_argv \n\t");    /* AC6 requires main to be declared without arguments */

#else
/* AC5 compiler: define __FILE and disable semihosting */
#pragma import(__use_no_semihosting)

struct __FILE
{
    int handle;
};

#endif

/* Semihosting stub functions, required for both AC5 and AC6 */
int _ttywrch(int ch)
{
    ch = ch;
    return ch;
}

void _sys_exit(int x)
{
    x = x;
}

char *_sys_command_string(char *cmd, int len)
{
    return NULL;
}

/* FILE is defined in stdio.h */
FILE __stdout;

/* Redirect fputc to USART1, enables printf output */
int fputc(int ch, FILE *f)
{
    while ((USART_UX->ISR & 0X40) == 0);    /* Wait for TX buffer empty */

    USART_UX->TDR = (uint8_t)ch;            /* Write character to TDR register */
    return ch;
}
#endif

/******************************************************************************************/

#if USART_EN_RX     /* If RX is enabled */

/* Receive buffer, max USART_REC_LEN bytes */
uint8_t g_usart_rx_buf[USART_REC_LEN];

/*  Receive status register:
 *  bit15:  Reception complete flag
 *  bit14:  Received 0x0D (carriage return)
 *  bit13~0: Number of valid bytes received
 */
uint16_t g_usart_rx_sta = 0;

#endif

uint8_t g_rx_buffer[RXBUFFERSIZE];          /* HAL UART receive buffer */

UART_HandleTypeDef g_uart1_handle;          /* UART handle */


/**
 * @brief       USART1 initialization
 * @param       baudrate: Baud rate (e.g., 115200)
 * @note        USART clock source defaults to rcc_pclk1/rcc_pclk2, 120 MHz.
 * @retval      None
 */
void usart_init(uint32_t baudrate)
{
    g_uart1_handle.Instance = USART_UX;                    /* USART1 */
    g_uart1_handle.Init.BaudRate = baudrate;               /* Baud rate */
    g_uart1_handle.Init.WordLength = UART_WORDLENGTH_8B;   /* 8-bit data */
    g_uart1_handle.Init.StopBits = UART_STOPBITS_1;        /* 1 stop bit */
    g_uart1_handle.Init.Parity = UART_PARITY_NONE;         /* No parity */
    g_uart1_handle.Init.HwFlowCtl = UART_HWCONTROL_NONE;   /* No hardware flow control */
    g_uart1_handle.Init.Mode = UART_MODE_TX_RX;            /* TX/RX mode */
    HAL_UART_Init(&g_uart1_handle);                        /* HAL_UART_Init() enables USART */

    /* Enable RX interrupt, configure RX buffer size and RXNE interrupt flag */
    HAL_UART_Receive_IT(&g_uart1_handle, (uint8_t *)g_rx_buffer, RXBUFFERSIZE);
}

/**
 * @brief       UART底层 MSP initialization
 * @param       huart: UART handle pointer
 * @note        Called by HAL_UART_Init().
 *              Configures clock, GPIO, and interrupt.
 * @retval      None
 */
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef gpio_init_struct;

    if (huart->Instance == USART_UX)                                /* USART1 MSP init */
    {
        USART_UX_CLK_ENABLE();                                      /* USART1 clock enable */
        USART_TX_GPIO_CLK_ENABLE();                                 /* TX pin clock enable */
        USART_RX_GPIO_CLK_ENABLE();                                 /* RX pin clock enable */

        gpio_init_struct.Pin = USART_TX_GPIO_PIN;                   /* USART1 TX pin */
        gpio_init_struct.Mode = GPIO_MODE_AF_PP;                    /* Alternate function push-pull */
        gpio_init_struct.Pull = GPIO_PULLUP;                        /* Pull-up */
        gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;              /* High speed */
        gpio_init_struct.Alternate = USART_TX_GPIO_AF;              /* AF = USART1 */
        HAL_GPIO_Init(USART_TX_GPIO_PORT, &gpio_init_struct);       /* Init TX pin */

        gpio_init_struct.Pin = USART_RX_GPIO_PIN;                   /* USART1 RX pin */
        gpio_init_struct.Alternate = USART_RX_GPIO_AF;              /* AF = USART1 */
        HAL_GPIO_Init(USART_RX_GPIO_PORT, &gpio_init_struct);       /* Init RX pin */

#if USART_EN_RX                                                     /* If RX is enabled */
        HAL_NVIC_EnableIRQ(USART_UX_IRQn);                          /* Enable USART1 interrupt */
        HAL_NVIC_SetPriority(USART_UX_IRQn, 3, 3);                  /* Preempt priority 3, sub priority 3 */
#endif
    }
}

#if USART_EN_RX     /* If RX is enabled */

/**
 * @brief       UART RX complete callback
 * @param       huart: UART handle pointer
 * @retval      None
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART_UX)                          /* USART1 */
    {
        if ((g_usart_rx_sta & 0x8000) == 0)                   /* Reception not yet complete */
        {
            if (g_usart_rx_sta & 0x4000)                      /* Already received 0x0D */
            {
                if (g_rx_buffer[0] != 0x0a)                   /* Check for 0x0A (expect 0x0D,0x0A pair) */
                {
                    g_usart_rx_sta = 0;                       /* Invalid, restart */
                }
                else
                {
                    g_usart_rx_sta |= 0x8000;                 /* Received 0x0A, mark reception complete */
                }
            }
            else                                              /* Haven't received 0x0D yet */
            {
                if (g_rx_buffer[0] == 0x0d)
                {
                    g_usart_rx_sta |= 0x4000;                 /* Mark: received 0x0D */
                }
                else
                {
                    g_usart_rx_buf[g_usart_rx_sta & 0X3FFF] = g_rx_buffer[0];   /* Store data in rx buffer */
                    g_usart_rx_sta++;

                    if (g_usart_rx_sta > (USART_REC_LEN - 1))
                    {
                        g_usart_rx_sta = 0;                   /* Buffer overflow, restart */
                    }
                }
            }
        }

        HAL_UART_Receive_IT(&g_uart1_handle, (uint8_t *)g_rx_buffer, RXBUFFERSIZE);
    }
}

/**
 * @brief       USART1 interrupt handler
 * @param       None
 * @retval      None
 */
void USART_UX_IRQHandler(void)
{
#if SYS_SUPPORT_OS                        /* If OS is used */
    OSIntEnter();
#endif

    HAL_UART_IRQHandler(&g_uart1_handle); /* Call HAL interrupt handler */

#if SYS_SUPPORT_OS                        /* If OS is used */
    OSIntExit();
#endif
}

#endif
