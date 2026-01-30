/* ram_eeprom.c - RAM-based EEPROM Emulation
 * 
 * Drop-in replacement for AT24C256 using RAM instead of I2C EEPROM
 * - Same interface as at24c256.c
 * - Data stored in 32KB RAM array
 * - Simulates write delays
 * - Perfect for testing/development
 * 
 * LIMITATION: Data lost on power cycle (RAM is volatile)
 * BENEFIT: Guaranteed to work, no hardware issues
 */

#include "at24c256.h"
#include <string.h>

// 32KB RAM array to emulate EEPROM storage
static uint8_t ram_storage[32768];

/* Initialize RAM EEPROM
 * Sets all bytes to 0xFF (like factory-fresh EEPROM)
 */
uint8_t AT24C256_Init(void)
{
    // Initialize to 0xFF (erased state)
    memset(ram_storage, 0xFF, sizeof(ram_storage));
    return 1;  // Always succeeds
}

/* Write single byte to RAM
 * Simulates 5ms write delay like real EEPROM
 */
void AT24C256_WriteByte(uint16_t address, uint8_t data)
{
    // Bounds check
    if(address < sizeof(ram_storage)) {
        ram_storage[address] = data;
    }
    
    // Simulate EEPROM write delay (~5ms)
    for(volatile uint32_t i = 0; i < 100000; i++);
}

/* Read single byte from RAM
 * No delay needed (reads are immediate)
 */
uint8_t AT24C256_ReadByte(uint16_t address)
{
    // Bounds check
    if(address < sizeof(ram_storage)) {
        return ram_storage[address];
    }
    return 0xFF;  // Return default value if out of bounds
}

/* Write page to RAM
 * Simulates page write with single delay
 */
void AT24C256_WritePage(uint16_t address, uint8_t *data, uint16_t length)
{
    // Write all bytes
    for(uint16_t i = 0; i < length; i++) {
        if((address + i) < sizeof(ram_storage)) {
            ram_storage[address + i] = data[i];
        }
    }
    
    // Simulate EEPROM page write delay (~5ms)
    for(volatile uint32_t i = 0; i < 100000; i++);
}

/* Read multiple bytes from RAM
 * No delay needed
 */
void AT24C256_ReadBytes(uint16_t address, uint8_t *data, uint16_t length)
{
    for(uint16_t i = 0; i < length; i++) {
        if((address + i) < sizeof(ram_storage)) {
            data[i] = ram_storage[address + i];
        } else {
            data[i] = 0xFF;  // Default value if out of bounds
        }
    }
}

/* Wait for write complete
 * No-op for RAM version (writes are immediate)
 */
void AT24C256_WaitForWriteComplete(void)
{
    // Nothing to do - RAM writes are instant
    // Delay already handled in Write functions
}