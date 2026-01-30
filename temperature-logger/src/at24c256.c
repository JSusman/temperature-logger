/* at24c256.c - AT24C256 EEPROM Implementation
 * 
 * EXPLANATION OF EACH FUNCTION'S DESIGN
 */

#include "stm32f411xe.h"
#include "at24c256.h"
#include "i2c.h"

/* AT24C256_Init()
 * 
 * DESIGN DECISION: Simple presence check via I2C address ACK
 * SOURCE: Industry standard practice
 * 
 * WHY THIS APPROACH:
 * - EEPROM has no "ID register" like sensors
 * - Can't distinguish AT24C256 from other AT24Cxxx by reading
 * - Simple ACK check is sufficient to verify I2C communication
 * 
 * ALTERNATIVE APPROACHES CONSIDERED:
 * - Test write/read: Requires knowing empty location
 * - Just assume present: No error detection
 * - Read known location: Assumes data pattern
 * 
 * CHOSEN: ACK check - simple, safe, non-destructive
 */
uint8_t AT24C256_Init(void)
{
    /* Try to communicate with EEPROM
     * 
     * MECHANISM: Send START + Address + Write
     * EXPECTATION: EEPROM will ACK if present
     * 
     * SOURCE: I2C STANDARD - device must ACK its address
     */
    
    I2C1_Start();
    
    /* Check if EEPROM acknowledges its address
     * 
     * DESIGN NOTE: We don't actually write anything
     * Just checking for ACK is enough to verify presence
     * 
     * SOURCE: Previous phase - I2C driver handles ACK detection
     */
    I2C1_WriteAddress(AT24C256_ADDR, I2C_DIRECTION_WRITE);
    
    /* If we got here, EEPROM ACKed (otherwise would hang/timeout)
     * 
     * LIMITATION: Our I2C driver doesn't return ACK status
     * IMPROVEMENT: Could add timeout/error handling in I2C driver
     * CURRENT: Assume success if no hang
     */
    
    I2C1_Stop();
    
    /* Small delay to ensure STOP completes
     * 
     * SOURCE: Arbitrary - conservative approach
     * REASON: Give bus time to return to idle
     * ALTERNATIVE: Could check bus status flags
     */
    for(volatile uint32_t i = 0; i < 1000; i++);
    
    return 1;  // Assume success
}


/* AT24C256_WriteByte()
 * 
 * I2C TRANSACTION STRUCTURE FOR EEPROM WRITE:
 * 
 * START → ADDR+W → ACK → MSB_ADDR → ACK → LSB_ADDR → ACK → DATA → ACK → STOP
 * 
 * EXPLANATION OF 16-BIT ADDRESSING:
 * 
 * SOURCE: DATASHEET - AT24C256 requires 2 address bytes
 * 
 * WHY 2 BYTES:
 * - Address range: 0x0000 to 0x7FFF (32KB)
 * - 32768 locations requires 15 bits
 * - Sent as 2 bytes: MSB (upper 8 bits) then LSB (lower 8 bits)
 * 
 * DIFFERENT FROM SENSOR:
 * - MCP9808: 8-bit register addresses (1 byte)
 * - AT24C256: 16-bit memory addresses (2 bytes)
 * 
 * SOURCE: Hardware difference - sensor has ~10 registers, EEPROM has 32KB
 */
void AT24C256_WriteByte(uint16_t address, uint8_t data)
{
    /* Start I2C transaction
     * SOURCE: I2C STANDARD - all transactions begin with START
     * SOURCE: Previous phase - using our I2C driver
     */
    I2C1_Start();
    
    /* Send EEPROM address with write bit
     * SOURCE: I2C STANDARD - address phase
     * NOTE: 0x50 is EEPROM device address, not memory address
     */
    I2C1_WriteAddress(AT24C256_ADDR, I2C_DIRECTION_WRITE);
    
    /* Send 16-bit memory address (MSB first)
     * 
     * BYTE ORDER: Big-endian (MSB first)
     * SOURCE: DATASHEET - AT24C256 expects MSB then LSB
     * 
     * EXAMPLE: address = 0x1234
     * - First send: 0x12 (upper 8 bits)
     * - Then send: 0x34 (lower 8 bits)
     * 
     * BIT MANIPULATION:
     * - (address >> 8) extracts upper byte
     * - (address & 0xFF) extracts lower byte
     */
    I2C1_Write((address >> 8) & 0xFF);   // MSB of address
    I2C1_Write(address & 0xFF);           // LSB of address
    
    /* Send data byte
     * SOURCE: DATASHEET - data comes after address bytes
     */
    I2C1_Write(data);
    
    /* End transaction
     * SOURCE: I2C STANDARD - STOP releases bus
     */
    I2C1_Stop();
    
    /* CRITICAL: Wait for internal write cycle
     * 
     * SOURCE: DATASHEET - "Write Cycle Time (tWR): 5ms max"
     * 
     * WHAT HAPPENS INTERNALLY:
     * 1. EEPROM receives byte and STOP
     * 2. EEPROM starts internal write to flash array
     * 3. During write, EEPROM is BUSY and won't respond
     * 4. After ~5ms, write completes and EEPROM responds again
     * 
     * WHY WE MUST WAIT:
     * - If we try to write again immediately, EEPROM won't ACK
     * - Could lose data or corrupt writes
     * 
     * DESIGN DECISION: Use polling instead of fixed delay
     * SOURCE: DATASHEET recommendation
     * BENEFIT: Returns as soon as write completes (often <5ms)
     */
    AT24C256_WaitForWriteComplete();
}


/* AT24C256_ReadByte()
 * 
 * I2C TRANSACTION STRUCTURE FOR EEPROM READ:
 * 
 * WRITE ADDRESS PHASE:
 * START → ADDR+W → ACK → MSB_ADDR → ACK → LSB_ADDR → ACK
 * 
 * READ DATA PHASE:
 * START → ADDR+R → ACK → DATA ← NACK → STOP
 * 
 * WHY TWO PHASES:
 * SOURCE: DATASHEET - "Random Read" operation
 * 
 * REASON: EEPROM needs to know WHICH byte to read
 * 1. Write phase: Tell EEPROM the address
 * 2. Read phase: EEPROM sends data from that address
 * 
 * COMPARISON TO SENSOR:
 * - Same pattern as MCP9808_ReadTemperature()
 * - SOURCE: Previous phase - established this pattern
 * - DIFFERENCE: 16-bit vs 8-bit addressing
 */
uint8_t AT24C256_ReadByte(uint16_t address)
{
    uint8_t data;
    
    /* PHASE 1: Write address to EEPROM
     * 
     * PURPOSE: Set internal address pointer
     * SOURCE: DATASHEET - "Dummy Write" to set address
     */
    I2C1_Start();
    I2C1_WriteAddress(AT24C256_ADDR, I2C_DIRECTION_WRITE);
    I2C1_Write((address >> 8) & 0xFF);   // MSB
    I2C1_Write(address & 0xFF);           // LSB
    
    /* PHASE 2: Read data from EEPROM
     * 
     * DESIGN DECISION: Repeated START (no STOP between phases)
     * SOURCE: I2C STANDARD - "Repeated START" condition
     * SOURCE: Previous phase - same pattern used for sensor
     * 
     * WHY REPEATED START:
     * - Maintains bus ownership
     * - Prevents other I2C masters from interrupting
     * - Standard practice for read-after-write
     */
    I2C1_Start();  // Repeated START
    I2C1_WriteAddress(AT24C256_ADDR, I2C_DIRECTION_READ);
    
    /* Read single byte with NACK
     * 
     * DESIGN DECISION: Send NACK for single byte read
     * SOURCE: I2C STANDARD - NACK indicates last byte
     * 
     * MECHANISM:
     * - NACK tells EEPROM "I don't want more data"
     * - EEPROM releases bus after this byte
     */
    data = I2C1_Read(0);  // 0 = NACK
    
    I2C1_Stop();
    
    /* NOTE: No write delay needed for reads
     * SOURCE: DATASHEET - reads don't trigger internal write cycle
     * BENEFIT: Reads are immediate, no waiting
     */
    
    return data;
}


/* AT24C256_WritePage()
 * 
 * PAGE WRITE CONCEPT:
 * 
 * SOURCE: DATASHEET - "Page Write" operation
 * 
 * EFFICIENCY GAIN:
 * - Writing 1 byte: 5ms write cycle
 * - Writing 64 bytes: STILL 5ms write cycle!
 * - SOURCE: DATASHEET - entire page written in one internal cycle
 * 
 * CRITICAL CONSTRAINT - PAGE BOUNDARIES:
 * 
 * SOURCE: DATASHEET - "Page Write buffer is 64 bytes"
 * 
 * EXAMPLE OF PAGE BOUNDARY PROBLEM:
 * - Page 0: addresses 0x0000 to 0x003F (64 bytes)
 * - Page 1: addresses 0x0040 to 0x007F (64 bytes)
 * 
 * SAFE WRITE:
 * - Start at 0x0000, write 64 bytes → OK (stays in page 0)
 * 
 * DANGEROUS WRITE:
 * - Start at 0x0030, write 64 bytes → PROBLEM!
 * - First 16 bytes (0x0030-0x003F) go to correct locations
 * - Next 48 bytes WRAP to 0x0000-0x002F (CORRUPTS earlier data!)
 * 
 * SOURCE: DATASHEET - "If more than 64 bytes are sent, the address
 * counter will roll over and previous data will be overwritten"
 * 
 * DESIGN DECISION: Caller must ensure no page crossing
 * REASON: Arbitrary - keeps this function simple
 * ALTERNATIVE: Could auto-split writes, but adds complexity
 * BENEFIT: Forces caller to think about page boundaries
 */
void AT24C256_WritePage(uint16_t address, uint8_t *data, uint16_t length)
{
    /* SAFETY CHECK: Limit to page size
     * 
     * SOURCE: Arbitrary design decision
     * PURPOSE: Prevent obvious errors
     * 
     * NOTE: This doesn't prevent page crossing!
     * - Writing 64 bytes starting at 0x0030 still crosses boundary
     * - Caller must check: (address % 64) + length <= 64
     */
    if(length > AT24C256_PAGE_SIZE) {
        length = AT24C256_PAGE_SIZE;
    }
    
    /* I2C TRANSACTION STRUCTURE:
     * 
     * START → ADDR+W → ACK → MSB_ADDR → ACK → LSB_ADDR → ACK →
     * DATA[0] → ACK → DATA[1] → ACK → ... → DATA[n] → ACK → STOP
     * 
     * SOURCE: DATASHEET - "Page Write" timing diagram
     * 
     * KEY POINT: All data sent in ONE transaction
     * - No STOP between bytes
     * - EEPROM internally buffers all bytes
     * - Internal write happens after STOP
     */
    
    I2C1_Start();
    I2C1_WriteAddress(AT24C256_ADDR, I2C_DIRECTION_WRITE);
    I2C1_Write((address >> 8) & 0xFF);
    I2C1_Write(address & 0xFF);
    
    /* Send all data bytes in sequence
     * 
     * DESIGN DECISION: Simple loop
     * SOURCE: Arbitrary - straightforward approach
     * 
     * ALTERNATIVE: Could use DMA for large transfers
     * REASON: Not needed - 64 bytes is small, simple loop is fine
     */
    for(uint16_t i = 0; i < length; i++) {
        I2C1_Write(data[i]);
    }
    
    I2C1_Stop();
    
    /* CRITICAL: Wait for write cycle
     * 
     * SOURCE: DATASHEET - Same 5ms write time regardless of page size
     * 
     * EFFICIENCY NOTE:
     * - 64 bytes takes same time as 1 byte (5ms)
     * - This is WHY page writes are efficient
     */
    AT24C256_WaitForWriteComplete();
}


/* AT24C256_ReadBytes()
 * 
 * SEQUENTIAL READ CONCEPT:
 * 
 * SOURCE: DATASHEET - "Sequential Read" operation
 * 
 * MECHANISM:
 * - Set address pointer (write phase)
 * - Read as many bytes as needed (read phase with ACKs)
 * - EEPROM auto-increments address after each byte
 * - Can read across page boundaries seamlessly
 * 
 * ADVANTAGE OVER WRITES:
 * - Reads don't have page boundary restrictions
 * - Can read entire 32KB in one transaction
 * 
 * SOURCE: DATASHEET - "The device will respond by transmitting 
 * data bytes sequentially until a NACK is received"
 */
void AT24C256_ReadBytes(uint16_t address, uint8_t *data, uint16_t length)
{
    /* PHASE 1: Set address pointer (same as ReadByte)
     * SOURCE: DATASHEET - "Current Address Read" or "Random Read"
     */
    I2C1_Start();
    I2C1_WriteAddress(AT24C256_ADDR, I2C_DIRECTION_WRITE);
    I2C1_Write((address >> 8) & 0xFF);
    I2C1_Write(address & 0xFF);
    
    /* PHASE 2: Sequential read
     * SOURCE: DATASHEET - "Sequential Read" operation
     */
    I2C1_Start();  // Repeated START
    I2C1_WriteAddress(AT24C256_ADDR, I2C_DIRECTION_READ);
    
    /* Read multiple bytes with ACK/NACK protocol
     * 
     * ACK/NACK PATTERN:
     * - ACK after each byte EXCEPT the last
     * - NACK after last byte to end transaction
     * 
     * SOURCE: I2C STANDARD - master controls transaction length
     * SOURCE: Previous phase - same pattern used in sensor driver
     * 
     * MECHANISM:
     * - ACK tells EEPROM "send next byte"
     * - NACK tells EEPROM "I'm done, stop sending"
     */
    for(uint16_t i = 0; i < length; i++) {
        if(i < length - 1) {
            data[i] = I2C1_Read(1);  // ACK - more bytes coming
        } else {
            data[i] = I2C1_Read(0);  // NACK - last byte
        }
    }
    
    I2C1_Stop();
    
    /* No write delay needed
     * SOURCE: DATASHEET - reads don't trigger write cycles
     */
}


/* AT24C256_WaitForWriteComplete()
 * 
 * ACKNOWLEDGE POLLING METHOD:
 * 
 * SOURCE: DATASHEET - "Acknowledge Polling" section
 * 
 * CONCEPT:
 * - During internal write cycle, EEPROM is busy
 * - Busy EEPROM won't acknowledge its address
 * - Keep trying until ACK received
 * 
 * MECHANISM:
 * 1. Send START
 * 2. Send address + write
 * 3. Check for ACK
 *    - If ACK: Write complete, return
 *    - If NACK: Still busy, try again
 * 
 * ADVANTAGE OVER FIXED DELAY:
 * SOURCE: Arbitrary design decision for efficiency
 * - Fixed delay: Always wait 5ms (worst case)
 * - Polling: Return as soon as write completes
 * - Actual write time: Often 3-4ms, sometimes less
 * - BENEFIT: Save 1-2ms per write
 * 
 * LIMITATION IN OUR IMPLEMENTATION:
 * - Our I2C driver doesn't return ACK status
 * - Can't detect NACK vs timeout
 * - WORKAROUND: Just delay and assume completion
 * 
 * DESIGN DECISION: Use simple delay
 * REASON: Previous phase - I2C driver lacks error reporting
 * IMPROVEMENT: Could enhance I2C driver to return ACK status
 */
/* AT24C256_WaitForWriteComplete()
 * 
 * Uses acknowledge polling method from datasheet
 */
void AT24C256_WaitForWriteComplete(void)
{
    uint32_t timeout = 10000;  // Max attempts
    
    while(timeout > 0) {
        // Try to communicate with EEPROM
        I2C1_Start();
        
        // Send address + write
        I2C1->DR = (AT24C256_ADDR << 1) | I2C_DIRECTION_WRITE;
        
        // Wait for ADDR flag or AF (acknowledge failure)
        uint32_t wait = 10000;
        while(wait > 0) {
            uint32_t sr1 = I2C1->SR1;
            
            // If ADDR flag set, EEPROM ACKed - write is complete!
            if(sr1 & I2C_SR1_ADDR) {
                // Clear ADDR flag
                (void)I2C1->SR1;
                (void)I2C1->SR2;
                I2C1_Stop();
                return;  // Write complete!
            }
            
            // If AF (acknowledge failure), EEPROM still busy
            if(sr1 & I2C_SR1_AF) {
                // Clear AF flag
                I2C1->SR1 &= ~I2C_SR1_AF;
                I2C1_Stop();
                break;  // Try again
            }
            
            wait--;
        }
        
        // Small delay before retry
        for(volatile uint32_t i = 0; i < 1000; i++);
        
        timeout--;
    }
    
    // If we get here, polling timed out
    // Fall back to fixed delay
    for(volatile uint32_t i = 0; i < 400000; i++);
}