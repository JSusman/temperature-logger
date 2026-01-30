/* mcp9808.h - MCP9808 Temperature Sensor Driver
 * 
 * MCP9808 is a high-accuracy digital temperature sensor
 * - I2C interface
 * - ±0.25°C typical accuracy
 * - 13-bit temperature resolution
 * - Address: 0x18 (configurable via A0, A1, A2 pins)
 */

#ifndef MCP9808_H
#define MCP9808_H

#include <stdint.h>

/* MCP9808 I2C Address
 * Base address when A2=A1=A0=0
 * Can be 0x18 to 0x1F depending on address pins
 */
#define MCP9808_ADDR            0x18

/* MCP9808 Register Addresses */
#define MCP9808_REG_CONFIG      0x01    // Configuration register
#define MCP9808_REG_UPPER_TEMP  0x02    // Alert temperature upper boundary
#define MCP9808_REG_LOWER_TEMP  0x03    // Alert temperature lower boundary  
#define MCP9808_REG_CRIT_TEMP   0x04    // Critical temperature
#define MCP9808_REG_TEMP        0x05    // Temperature register (what we'll read)
#define MCP9808_REG_MANUF_ID    0x06    // Manufacturer ID (should be 0x0054)
#define MCP9808_REG_DEVICE_ID   0x07    // Device ID (should be 0x0400)
#define MCP9808_REG_RESOLUTION  0x08    // Resolution configuration

/* Expected ID values */
#define MCP9808_MANUF_ID        0x0054  // Microchip manufacturer ID
#define MCP9808_DEVICE_ID       0x0400  // MCP9808 device ID (upper byte)

/* Function prototypes */

/* Initialize MCP9808 sensor
 * Verifies device is present and responsive
 * Returns: 1 if successful, 0 if failed
 */
uint8_t MCP9808_Init(void);

/* Read 16-bit Device ID register
 * Returns: Device ID (should be 0x0400 for MCP9808)
 */
uint16_t MCP9808_ReadDeviceID(void);

/* Read 16-bit Manufacturer ID register
 * Returns: Manufacturer ID (should be 0x0054 for Microchip)
 */
uint16_t MCP9808_ReadManufID(void);

/* Read temperature from sensor
 * Returns: Temperature in degrees Celsius (float)
 */
float MCP9808_ReadTemperature(void);

#endif // MCP9808_H