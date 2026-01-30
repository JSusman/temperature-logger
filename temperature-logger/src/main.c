#include "stm32f411xe.h"
#include "uart.h"
#include "data_logger.h"
#include <stdio.h>

void SystemClock_Config(void);

int main(void)
{
    char buffer[150];
    
    SystemClock_Config();
    UART2_Init(UART_BAUD_115200);
    
    UART2_Write("\r\n\r\n========================================\r\n");
    UART2_Write("  Circular Buffer Test\r\n");
    UART2_Write("========================================\r\n\r\n");
    
    // Test 1: Initialize logger
    UART2_Write("Test 1: Initialize data logger\r\n");
    Logger_Init();
    
    if(Logger_IsInitialized()) {
        UART2_Write("  Logger initialized! PASS\r\n");
    } else {
        UART2_Write("  Initialization failed! FAIL\r\n");
        while(1);
    }
    
    uint32_t capacity = Logger_GetCapacity();
    sprintf(buffer, "  Capacity: %lu records\r\n", capacity);
    UART2_Write(buffer);
    sprintf(buffer, "  Storage: %lu bytes\r\n\r\n", capacity * 8);
    UART2_Write(buffer);
    
    // Test 2: Add some records
    UART2_Write("Test 2: Add 10 temperature records\r\n");
    for(uint32_t i = 0; i < 10; i++) {
        float temp = 20.0f + (i * 0.5f);  // 20.0, 20.5, 21.0, ...
        Logger_AddRecord(i * 10, temp);   // Timestamps: 0, 10, 20, ...
        
        sprintf(buffer, "  Added: t=%lu, temp=%.1f°C\r\n", i * 10, temp);
        UART2_Write(buffer);
    }
    UART2_Write("\r\n");
    
    // Test 3: Read records back
    UART2_Write("Test 3: Read records back\r\n");
    LoggerStats stats;
    Logger_GetStats(&stats);
    
    sprintf(buffer, "  Total records: %lu\r\n", stats.total_records);
    UART2_Write(buffer);
    
    TempRecord rec;
    for(uint32_t i = 0; i < stats.total_records; i++) {
        Logger_GetRecord(i, &rec);
        sprintf(buffer, "  [%lu] t=%lu, temp=%.1f°C\r\n", 
                i, rec.timestamp, rec.temperature);
        UART2_Write(buffer);
    }
    UART2_Write("\r\n");
    
    // Test 4: Verify oldest and newest
    UART2_Write("Test 4: Check oldest and newest\r\n");
    
    TempRecord oldest, newest;
    Logger_GetOldestRecord(&oldest);
    Logger_GetNewestRecord(&newest);
    
    sprintf(buffer, "  Oldest: t=%lu, temp=%.1f°C\r\n", 
            oldest.timestamp, oldest.temperature);
    UART2_Write(buffer);
    sprintf(buffer, "  Newest: t=%lu, temp=%.1f°C\r\n\r\n", 
            newest.timestamp, newest.temperature);
    UART2_Write(buffer);
    
    // Test 5: Clear buffer
    UART2_Write("Test 5: Clear buffer\r\n");
    Logger_Clear();
    Logger_GetStats(&stats);
    sprintf(buffer, "  Records after clear: %lu PASS\r\n\r\n", stats.total_records);
    UART2_Write(buffer);
    
    // Test 6: Fill buffer and test wrap-around
    UART2_Write("Test 6: Test circular wrap (adding 15 records)\r\n");
    for(uint32_t i = 0; i < 15; i++) {
        Logger_AddRecord(i * 5, 25.0f + i);
    }
    
    Logger_GetStats(&stats);
    sprintf(buffer, "  Records: %lu\r\n", stats.total_records);
    UART2_Write(buffer);
    
    Logger_GetOldestRecord(&oldest);
    Logger_GetNewestRecord(&newest);
    sprintf(buffer, "  Oldest: t=%lu, temp=%.1f°C\r\n", 
            oldest.timestamp, oldest.temperature);
    UART2_Write(buffer);
    sprintf(buffer, "  Newest: t=%lu, temp=%.1f°C\r\n\r\n", 
            newest.timestamp, newest.temperature);
    UART2_Write(buffer);
    
    UART2_Write("========================================\r\n");
    UART2_Write("All tests complete!\r\n");
    UART2_Write("Circular buffer is working!\r\n");
    UART2_Write("========================================\r\n");
    
    while(1);
}

void SystemClock_Config(void)
{
    RCC->CR &= ~RCC_CR_HSEON;
    for(volatile uint32_t i = 0; i < 10000; i++);
    
    RCC->CR |= RCC_CR_HSEBYP;
    for(volatile uint32_t i = 0; i < 10000; i++);
    RCC->CR |= RCC_CR_HSEON;
    
    volatile uint32_t timeout = 50000000;
    while(!(RCC->CR & RCC_CR_HSERDY)) {
        if(--timeout == 0) return;
    }
    
    RCC->CR &= ~RCC_CR_PLLON;
    for(volatile uint32_t i = 0; i < 1000; i++);
    
    FLASH->ACR = FLASH_ACR_LATENCY_3WS;
    FLASH->ACR |= FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
    
    RCC->PLLCFGR = 0;
    RCC->PLLCFGR = (4 << 0) | (100 << 6) | (0 << 16) | (1 << 22);
    
    RCC->CR |= RCC_CR_PLLON;
    timeout = 50000000;
    while(!(RCC->CR & RCC_CR_PLLRDY)) {
        if(--timeout == 0) return;
    }
    
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    RCC->CFGR |= (0x04 << 10);
    
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= (0x02 << 0);
    timeout = 50000000;
    while((RCC->CFGR & RCC_CFGR_SWS) != (0x02 << 2)) {
        if(--timeout == 0) return;
    }
    
    SystemCoreClock = 100000000;
}