/* mcp9808.c - MCP9808 Temperature Sensor Implementation
 * 
 * Learning concepts:
 * - I2C register access patterns
 * - Multi-byte register reads
 * - Data format conversion (raw → temperature)
 * - Device initialization and verification
 */

#include "stm32f411xe.h"
#include "mcp9808.h"
#include "i2c.h"

/* MCP9808_Init()
 * 
 * Initializes MCP9808 sensor and verifies communication
 * 
 * Steps:
 * 1. Attempt to read Device ID
 * 2. Verify it matches expected value (0x0400)
 * 
 * Returns: 1 if successful, 0 if failed
 */
uint8_t MCP9808_Init(void)
{
    uint16_t device_id;
    
    // Small delay to let sensor power up
    for(volatile uint32_t i = 0; i < 100000; i++);
    
    // Read device ID to verify sensor is present
    device_id = MCP9808_ReadDeviceID();
    
    // Check if device ID matches (upper byte should be 0x04)
    if((device_id & 0xFF00) == MCP9808_DEVICE_ID) {
        return 1;  // Success
    }
    
    return 0;  // Failed - sensor not responding or wrong ID
}


/* MCP9808_ReadDeviceID()
 * 
 * Reads the 16-bit Device ID register
 * 
 * I2C Transaction:
 * 1. Write register address (0x07)
 * 2. Repeated START
 * 3. Read 2 bytes (upper byte, lower byte)
 * 
 * Returns: 16-bit device ID (should be 0x0400)
 */
uint16_t MCP9808_ReadDeviceID(void)
{
    uint8_t upper_byte, lower_byte;
    
    /* Write Phase: Send register address */
    I2C1_Start();                                   // Generate START
    I2C1_WriteAddress(MCP9808_ADDR, I2C_DIRECTION_WRITE);  // Address + Write
    I2C1_Write(MCP9808_REG_DEVICE_ID);             // Register address
    
    /* Read Phase: Read 2 bytes */
    I2C1_Start();                                   // Repeated START
    I2C1_WriteAddress(MCP9808_ADDR, I2C_DIRECTION_READ);   // Address + Read
    upper_byte = I2C1_Read(1);                      // Read upper byte, send ACK
    lower_byte = I2C1_Read(0);                      // Read lower byte, send NACK
    I2C1_Stop();                                    // Generate STOP
    
    /* Combine bytes into 16-bit value
     * MCP9808 sends MSB first (big-endian)
     */
    return (upper_byte << 8) | lower_byte;
}


/* MCP9808_ReadManufID()
 * 
 * Reads the 16-bit Manufacturer ID register
 * Same process as ReadDeviceID but different register
 * 
 * Returns: 16-bit manufacturer ID (should be 0x0054)
 */
uint16_t MCP9808_ReadManufID(void)
{
    uint8_t upper_byte, lower_byte;
    
    I2C1_Start();
    I2C1_WriteAddress(MCP9808_ADDR, I2C_DIRECTION_WRITE);
    I2C1_Write(MCP9808_REG_MANUF_ID);
    
    I2C1_Start();
    I2C1_WriteAddress(MCP9808_ADDR, I2C_DIRECTION_READ);
    upper_byte = I2C1_Read(1);
    lower_byte = I2C1_Read(0);
    I2C1_Stop();
    
    return (upper_byte << 8) | lower_byte;
}


/* MCP9808_ReadTemperature()
 * 
 * Reads temperature from MCP9808 and converts to Celsius
 * 
 * Temperature Register Format (16 bits):
 * Bit 15-13: Alert flags (ignore for now)
 * Bit 12: Sign bit (0=positive, 1=negative)
 * Bit 11-0: Temperature data
 * 
 * Resolution: 0.0625°C per LSB (1/16th degree)
 * 
 * Conversion:
 * If Sign=0: Temp = (upper & 0x0F) × 16 + lower / 16
 * If Sign=1: Temp = 256 - ((upper & 0x0F) × 16 + lower / 16)
 * 
 * Returns: Temperature in °C
 */
float MCP9808_ReadTemperature(void)
{
    uint8_t upper_byte, lower_byte;
    float temperature;
    
    /* Read temperature register (same I2C sequence as ID registers) */
    I2C1_Start();
    I2C1_WriteAddress(MCP9808_ADDR, I2C_DIRECTION_WRITE);
    I2C1_Write(MCP9808_REG_TEMP);
    
    I2C1_Start();
    I2C1_WriteAddress(MCP9808_ADDR, I2C_DIRECTION_READ);
    upper_byte = I2C1_Read(1);
    lower_byte = I2C1_Read(0);
    I2C1_Stop();
    
    /* Clear flag bits (bits 15-13) from upper byte */
    upper_byte = upper_byte & 0x1F;
    
    /* Check sign bit (bit 12) */
    if((upper_byte & 0x10) == 0x10) {
        /* Temperature is negative
         * Clear sign bit and calculate
         */
        upper_byte = upper_byte & 0x0F;
        temperature = 256.0 - (upper_byte * 16.0 + lower_byte / 16.0);
    } else {
        /* Temperature is positive */
        temperature = (upper_byte * 16.0) + (lower_byte / 16.0);
    }
    
    return temperature;
}