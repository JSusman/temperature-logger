/* data_logger.h - Temperature Data Logger with Circular Buffer
 * 
 * DESIGN OVERVIEW:
 * 
 * This module manages a circular buffer in EEPROM (currently RAM-based)
 * for storing temperature readings with timestamps.
 * 
 * MEMORY MAP:
 * 0x0000-0x00FF: Metadata (256 bytes)
 *   - Magic number (4 bytes) - validates buffer is initialized
 *   - Write pointer (4 bytes) - where next record goes
 *   - Record count (4 bytes) - total records stored
 *   - Sample interval (4 bytes) - seconds between samples
 *   - Reserved (240 bytes) - for future expansion
 * 
 * 0x0100-0x7FFF: Data Records (32,512 bytes)
 *   - Each record: 8 bytes (timestamp + temperature)
 *   - Capacity: 4,064 records
 * 
 * CIRCULAR BUFFER BEHAVIOR:
 * - Writes advance write pointer
 * - When buffer full, oldest data automatically overwritten
 * - Records stored in time order (newest = highest pointer)
 */

#ifndef DATA_LOGGER_H
#define DATA_LOGGER_H

#include <stdint.h>

/* Memory Layout Configuration
 * 
 * SOURCE: Arbitrary design decision
 * REASON: 256-byte metadata gives room for future features
 */
#define LOGGER_METADATA_START   0x0000
#define LOGGER_METADATA_SIZE    256

#define LOGGER_DATA_START       0x0100
#define LOGGER_DATA_SIZE        (32768 - LOGGER_METADATA_SIZE)  // 32,512 bytes

/* Magic Number for Buffer Validation
 * 
 * SOURCE: Industry standard practice
 * REASON: Detect uninitialized or corrupted EEPROM
 * VALUE: "TMPLOG" in ASCII hex
 */
#define LOGGER_MAGIC            0x544D504C  // "TMPL"

/* Default Sample Interval
 * 
 * SOURCE: Arbitrary - 10 seconds is good for testing
 * REASON: Fast enough to see data accumulate, slow enough to not overwhelm
 */
#define LOGGER_DEFAULT_INTERVAL 10  // seconds

/* Temperature Record Structure
 * 
 * DESIGN DECISION: 8-byte fixed-size records
 * SOURCE: Hardware constraint - EEPROM page size is 64 bytes
 * BENEFIT: 8 divides evenly into 64 (8 records per page)
 * 
 * DESIGN DECISION: uint32_t timestamp
 * SOURCE: Arbitrary - 32 bits gives ~136 years of seconds
 * ALTERNATIVE: Could use RTC with actual date/time
 * 
 * DESIGN DECISION: float temperature
 * SOURCE: Previous phase - MCP9808 returns float
 * ALTERNATIVE: Could use fixed-point (int16_t centidegrees)
 */
typedef struct {
    uint32_t timestamp;      // Seconds since power-on (4 bytes)
    float temperature;       // Temperature in Celsius (4 bytes)
} __attribute__((packed)) TempRecord;  // Total: 8 bytes

/* Buffer Metadata Structure
 * 
 * DESIGN DECISION: Stored at address 0x0000
 * SOURCE: Industry standard - metadata at known location
 * BENEFIT: Can always find buffer state
 */
typedef struct {
    uint32_t magic;          // Magic number for validation
    uint32_t write_ptr;      // Next write address (offset from DATA_START)
    uint32_t record_count;   // Total records stored (saturates at capacity)
    uint32_t sample_interval;// Seconds between samples
    uint8_t reserved[240];   // Reserved for future use
} __attribute__((packed)) LoggerMetadata;

/* Buffer Statistics
 * 
 * DESIGN DECISION: Separate from metadata
 * SOURCE: Arbitrary - calculated on-demand vs stored
 * BENEFIT: No EEPROM wear from frequent stat updates
 */
typedef struct {
    uint32_t total_records;   // Total records in buffer
    uint32_t capacity;        // Maximum records buffer can hold
    uint32_t oldest_timestamp;// Timestamp of oldest record
    uint32_t newest_timestamp;// Timestamp of newest record
    uint8_t is_full;          // 1 if buffer has wrapped around
} LoggerStats;

/* Function Prototypes */

/* Logger_Init - Initialize the data logger
 * 
 * DESIGN DECISION: Clear existing data on init
 * SOURCE: Arbitrary choice for development
 * ALTERNATIVE: Could preserve existing data
 * 
 * Returns: 1 if successful, 0 if EEPROM failure
 */
uint8_t Logger_Init(void);

/* Logger_IsInitialized - Check if buffer has been initialized
 * 
 * MECHANISM: Checks for magic number at metadata location
 * SOURCE: Industry standard practice
 * 
 * Returns: 1 if initialized, 0 if virgin/corrupt
 */
uint8_t Logger_IsInitialized(void);

/* Logger_AddRecord - Store a temperature reading
 * 
 * Parameters:
 *   timestamp - Seconds since power-on
 *   temperature - Temperature in Celsius
 * 
 * DESIGN DECISION: Automatic wrap-around
 * SOURCE: Circular buffer definition
 * BEHAVIOR: Overwrites oldest data when full
 */
void Logger_AddRecord(uint32_t timestamp, float temperature);

/* Logger_GetRecord - Retrieve a record by index
 * 
 * Parameters:
 *   index - Record index (0 = oldest, count-1 = newest)
 *   record - Pointer to store retrieved record
 * 
 * DESIGN DECISION: Index-based access
 * SOURCE: Arbitrary - simplifies iteration
 * ALTERNATIVE: Could use timestamp-based lookup
 * 
 * Returns: 1 if successful, 0 if index out of range
 */
uint8_t Logger_GetRecord(uint32_t index, TempRecord *record);

/* Logger_GetOldestRecord - Get oldest record in buffer */
uint8_t Logger_GetOldestRecord(TempRecord *record);

/* Logger_GetNewestRecord - Get newest record in buffer */
uint8_t Logger_GetNewestRecord(TempRecord *record);

/* Logger_GetStats - Get buffer statistics
 * 
 * Parameters:
 *   stats - Pointer to store statistics
 * 
 * DESIGN DECISION: Calculate on demand
 * SOURCE: Arbitrary - avoids EEPROM wear
 * COST: Requires reading metadata + oldest/newest records
 */
void Logger_GetStats(LoggerStats *stats);

/* Logger_Clear - Erase all data
 * 
 * DESIGN DECISION: Reset pointers, don't erase EEPROM
 * SOURCE: Arbitrary - faster, less wear
 * BENEFIT: Old data still readable until overwritten
 */
void Logger_Clear(void);

/* Logger_SetSampleInterval - Configure sampling rate
 * 
 * Parameters:
 *   interval - Seconds between samples
 * 
 * DESIGN DECISION: Store in EEPROM metadata
 * SOURCE: Arbitrary - persists across resets
 */
void Logger_SetSampleInterval(uint32_t interval);

/* Logger_GetSampleInterval - Get current sampling rate */
uint32_t Logger_GetSampleInterval(void);

/* Logger_GetCapacity - Get maximum records buffer can hold
 * 
 * CALCULATION: DATA_SIZE / sizeof(TempRecord)
 * SOURCE: Hardware constraint
 */
uint32_t Logger_GetCapacity(void);

#endif // DATA_LOGGER_H