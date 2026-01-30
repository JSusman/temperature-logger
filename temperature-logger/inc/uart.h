/* uart.h - UART2 driver for STM32F411RE
 * 
 * UART2 is connected to ST-Link virtual COM port:
 * - PA2 = USART2_TX
 * - PA3 = USART2_RX
 * 
 * Configuration: 115200 baud, 8N1 (8 data bits, no parity, 1 stop bit)
 */

#ifndef UART_H
#define UART_H

#include <stdint.h>

// Baud rate options
#define UART_BAUD_9600      9600
#define UART_BAUD_115200    115200

// Function prototypes

/* Initialize UART2 at specified baud rate
 * Parameters:
 *   baud_rate - communication speed (use UART_BAUD_xxx defines)
 */
void UART2_Init(uint32_t baud_rate);

/* Send a single character via UART2
 * Parameters:
 *   ch - character to send
 */
void UART2_WriteChar(char ch);

/* Send a null-terminated string via UART2
 * Parameters:
 *   str - pointer to string to send
 */
void UART2_Write(char *str);

#endif // UART_H