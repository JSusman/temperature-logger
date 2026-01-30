/* i2c.h - I2C1 driver for STM32F411RE
 * 
 * I2C1 Configuration:
 * - PB8 = I2C1_SCL (Alternate Function 4)
 * - PB9 = I2C1_SDA (Alternate Function 4)
 * - Speed: 100 kHz (Standard Mode)
 * - 7-bit addressing
 * 
 * External pull-up resistors required on SDA and SCL (4.7kΩ typical)
 */

#ifndef I2C_H
#define I2C_H

#include <stdint.h>

/* I2C speed options */
#define I2C_SPEED_STANDARD      100000   // 100 kHz
#define I2C_SPEED_FAST          400000   // 400 kHz

/* I2C direction for address phase */
#define I2C_DIRECTION_WRITE     0
#define I2C_DIRECTION_READ      1

/* Function prototypes */

/* Initialize I2C1 at specified speed
 * Parameters:
 *   speed - I2C clock speed in Hz (use I2C_SPEED_xxx defines)
 */
void I2C1_Init(uint32_t speed);

/* Generate START condition
 * Puts I2C bus in master mode and generates START
 */
void I2C1_Start(void);

/* Generate STOP condition
 * Releases bus back to idle state
 */
void I2C1_Stop(void);

/* Send address byte with R/W bit
 * Parameters:
 *   address - 7-bit slave address
 *   direction - I2C_DIRECTION_WRITE or I2C_DIRECTION_READ
 */
void I2C1_WriteAddress(uint8_t address, uint8_t direction);

/* Write a single byte to I2C bus
 * Parameters:
 *   data - byte to transmit
 */
void I2C1_Write(uint8_t data);

/* Read a single byte from I2C bus
 * Parameters:
 *   ack - 1 to send ACK (more bytes coming), 0 to send NACK (last byte)
 * Returns:
 *   received byte
 */
uint8_t I2C1_Read(uint8_t ack);

#endif // I2C_H