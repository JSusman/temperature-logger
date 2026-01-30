/* uart.c - UART2 driver implementation */

#include "stm32f411xe.h"
#include "uart.h"

void UART2_Init(uint32_t baud_rate)
{
    /* Enable clocks */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    
    /* Configure PA2 (TX) and PA3 (RX) */
    // PA2 - TX
    GPIOA->MODER &= ~(0x3 << (2 * 2));
    GPIOA->MODER |= (0x2 << (2 * 2));       // Alternate function
    GPIOA->AFR[0] &= ~(0xF << (2 * 4));
    GPIOA->AFR[0] |= (7 << (2 * 4));        // AF7 = USART2
    GPIOA->OSPEEDR |= (0x3 << (2 * 2));     // High speed
    
    // PA3 - RX
    GPIOA->MODER &= ~(0x3 << (3 * 2));
    GPIOA->MODER |= (0x2 << (3 * 2));       // Alternate function
    GPIOA->AFR[0] &= ~(0xF << (3 * 4));
    GPIOA->AFR[0] |= (7 << (3 * 4));        // AF7 = USART2
    GPIOA->OSPEEDR |= (0x3 << (3 * 2));     // High speed
    
    /* Configure UART */
    USART2->CR1 = 0;  // Disable UART first
    USART2->CR2 = 0;
    USART2->CR3 = 0;
    
    /* Set baud rate - Direct calculation for 115200 @ APB1=50MHz */
    if(baud_rate == 115200) {
        // For 115200 @ 50MHz APB1: BRR = 434 (0x1B2)
        // Calculation: 50000000 / (16 * 115200) = 27.126
        // Mantissa = 27, Fraction = 2
        // BRR = (27 << 4) | 2 = 0x1B2
        USART2->BRR = 0x1B2;
    } else if(baud_rate == 9600) {
        // For 9600 @ 50MHz APB1: BRR = 5208 (0x1458)
        USART2->BRR = 0x1458;
    } else {
        // Generic calculation
        uint32_t usartdiv = (50000000 + (baud_rate / 2)) / baud_rate;
        USART2->BRR = usartdiv;
    }
    
    /* Enable UART, TX, RX */
    USART2->CR1 |= USART_CR1_UE;   // Enable USART
    USART2->CR1 |= USART_CR1_TE;   // Enable transmitter
    USART2->CR1 |= USART_CR1_RE;   // Enable receiver
}

void UART2_WriteChar(char ch)
{
    /* Wait for TXE (Transmit Data Register Empty) */
    while(!(USART2->SR & USART_SR_TXE));
    
    /* Write character to data register */
    USART2->DR = ch;
}

void UART2_Write(char *str)
{
    while(*str)
    {
        UART2_WriteChar(*str++);
    }
}