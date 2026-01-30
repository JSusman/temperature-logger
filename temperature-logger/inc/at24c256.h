/* at24c256.h - AT24C256 EEPROM Driver
 * 
 * AT24C256: 32KB I2C EEPROM
 * - Address: 0x50 (when A0=A1=A2=0)
 * - Memory: 32,768 bytes (0x0000 to 0x7FFF)
 * - Pages: 512 pages × 64 bytes
 * - Write time: 5ms max
 * 
 * DESIGN DECISIONS EXPLAINED:
 * 
 * 1. Using same I2C bus as MCP9808
 *    SOURCE: Previous phase - I2C1 already configured
 *    BENEFIT: No additional hardware needed
 * 
 * 2. Address 0x50
 *    SOURCE: DATASHEET - AT24C256 fixed device type code
 *    NOTE: Different from sensor (0x18), no conflict
 * 
 * 3. Page size 64 bytes
 *    SOURCE: DATASHEET - Hardware constraint
 *    IMPACT: Must handle page boundaries in software
 * 
 * 4. 5ms write delay
 *    SOURCE: DATASHEET - Internal EEPROM write cycle time
 *    IMPACT: Must wait after each write operation
 */

#ifndef AT24C256_H
#define AT24C256_H

#include <stdint.h>

/* EEPROM I2C Address 
 * SOURCE: DATASHEET
 * AT24C256 device type code: 1010 (bits 7-4)
 * A2, A1, A0 pins: 000 (bits 3-1) - tied to GND on our board
 * Result: 0b1010000 = 0x50
 */
#define AT24C256_ADDR           0x50

/* EEPROM Memory Organization
 * SOURCE: DATASHEET
 * Total capacity and page structure defined by chip design
 */
#define AT24C256_SIZE           32768    // 32KB total (2^15 bytes)
#define AT24C256_PAGE_SIZE      64       // 64 bytes per page
#define AT24C256_NUM_PAGES      512      // 32768 / 64 = 512 pages

/* Write Timing
 * SOURCE: DATASHEET Table "AC Characteristics"
 * tWR (Write Cycle Time): 5ms maximum
 * 
 * DESIGN CHOICE: We use 6ms to be safe
 * REASON: Arbitrary safety margin - accounts for clock tolerance
 */
#define AT24C256_WRITE_DELAY_MS 6

/* Function Prototypes */

/* Initialize EEPROM
 * 
 * DESIGN DECISION: Just verify device presence
 * SOURCE: Industry standard practice
 * ALTERNATIVE: Could read ID or test write, but simple presence check sufficient
 * 
 * Returns: 1 if EEPROM responds, 0 if not found
 */
uint8_t AT24C256_Init(void);

/* Write single byte to EEPROM
 * 
 * Parameters:
 *   address - 16-bit memory address (0x0000 to 0x7FFF)
 *   data - byte to write
 * 
 * DESIGN DECISION: 16-bit address parameter
 * SOURCE: DATASHEET - AT24C256 uses 16-bit addressing
 * IMPACT: Different from sensor's 8-bit register addressing
 * 
 * DESIGN DECISION: Blocking function (waits for write to complete)
 * SOURCE: Arbitrary choice - simplicity over performance
 * ALTERNATIVE: Could use polling or callback, but adds complexity
 */
void AT24C256_WriteByte(uint16_t address, uint8_t data);

/* Read single byte from EEPROM
 * 
 * Parameters:
 *   address - 16-bit memory address (0x0000 to 0x7FFF)
 * 
 * Returns: byte read from memory
 * 
 * DESIGN DECISION: No write delay needed for reads
 * SOURCE: DATASHEET - reads can happen immediately
 */
uint8_t AT24C256_ReadByte(uint16_t address);

/* Write multiple bytes (up to one page)
 * 
 * Parameters:
 *   address - starting 16-bit memory address
 *   data - pointer to data buffer
 *   length - number of bytes to write (max 64)
 * 
 * DESIGN DECISION: Page write function
 * SOURCE: DATASHEET - hardware supports page writes for efficiency
 * BENEFIT: Writing 64 bytes takes same time as 1 byte (5ms)
 * 
 * CRITICAL CONSTRAINT: Must not cross page boundary
 * SOURCE: DATASHEET - crossing boundary causes data wrap (corruption)
 * IMPACT: Caller must handle page boundaries
 * 
 * DESIGN DECISION: Length limited to AT24C256_PAGE_SIZE
 * SOURCE: DATASHEET - hardware constraint
 * ALTERNATIVE: Could auto-split across pages, but adds complexity
 */
void AT24C256_WritePage(uint16_t address, uint8_t *data, uint16_t length);

/* Read multiple bytes (can cross pages)
 * 
 * Parameters:
 *   address - starting 16-bit memory address
 *   data - pointer to buffer to store data
 *   length - number of bytes to read
 * 
 * DESIGN DECISION: Can read across pages
 * SOURCE: DATASHEET - sequential reads automatically increment address
 * BENEFIT: No page boundary concerns for reads
 * 
 * DESIGN DECISION: No length limit
 * SOURCE: Hardware supports sequential reads of any length
 * ALTERNATIVE: Could limit for safety, but unnecessary
 */
void AT24C256_ReadBytes(uint16_t address, uint8_t *data, uint16_t length);

/* Helper: Wait for write cycle to complete
 * 
 * DESIGN DECISION: Polling method (check for ACK)
 * SOURCE: DATASHEET - recommended method for detecting write completion
 * MECHANISM: EEPROM won't ACK while busy writing
 * 
 * ALTERNATIVE: Could just delay 5ms, but polling is more efficient
 * BENEFIT: Returns immediately when write completes (often <5ms)
 */
void AT24C256_WaitForWriteComplete(void);

#endif // AT24C256_H