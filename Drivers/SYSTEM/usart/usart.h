/**
 * @file        usart.h
 * @version     V1.1
 * @brief       USART1 initialization and printf support
 */

#ifndef __USART_H
#define __USART_H

#include "stdio.h"
#include "./SYSTEM/sys/sys.h"


/*******************************************************************************************************/
/* Pin configuration */

#define USART_TX_GPIO_PORT              GPIOA
#define USART_TX_GPIO_PIN               GPIO_PIN_9
#define USART_TX_GPIO_AF                GPIO_AF7_USART1
#define USART_TX_GPIO_CLK_ENABLE()      do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)   /* PAx clock enable */

#define USART_RX_GPIO_PORT              GPIOA
#define USART_RX_GPIO_PIN               GPIO_PIN_10
#define USART_RX_GPIO_AF                GPIO_AF7_USART1
#define USART_RX_GPIO_CLK_ENABLE()      do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)   /* PAx clock enable */

#define USART_UX                        USART1
#define USART_UX_IRQn                   USART1_IRQn
#define USART_UX_IRQHandler             USART1_IRQHandler
#define USART_UX_CLK_ENABLE()           do{ __HAL_RCC_USART1_CLK_ENABLE(); }while(0)  /* USART1 clock enable */

#define USART_REC_LEN   200                     /* Max receive bytes: 200 */
#define USART_EN_RX     1                       /* RX: 1=enabled, 0=disabled */
#define RXBUFFERSIZE    1                       /* HAL RX buffer size */

extern UART_HandleTypeDef g_uart1_handle;       /* UART handle */

extern uint8_t  g_usart_rx_buf[USART_REC_LEN];  /* Receive buffer, max USART_REC_LEN bytes */
extern uint16_t g_usart_rx_sta;                 /* Receive status register */
extern uint8_t g_rx_buffer[RXBUFFERSIZE];       /* HAL UART receive buffer */

/*******************************************************************************************************/

void usart_init(uint32_t baudrate);             /* USART1 initialization */

#endif
