/* data_logger.c - Temperature Data Logger Implementation */

#include "data_logger.h"
#include "at24c256.h"
#include <string.h>

/* Private helper functions */
static uint32_t calculate_record_address(uint32_t index);
static void write_metadata(LoggerMetadata *meta);
static void read_metadata(LoggerMetadata *meta);

/* Logger_Init - Initialize or reset the data logger
 * 
 * INITIALIZATION SEQUENCE:
 * 1. Create metadata structure
 * 2. Set magic number (validates initialization)
 * 3. Reset pointers and counters
 * 4. Write metadata to EEPROM
 * 
 * SOURCE: Standard initialization pattern
 */
uint8_t Logger_Init(void)
{
    LoggerMetadata meta;
    
    // Set magic number
    meta.magic = LOGGER_MAGIC;
    
    // Reset circular buffer pointers
    meta.write_ptr = 0;
    meta.record_count = 0;
    
    // Set default sample interval
    meta.sample_interval = LOGGER_DEFAULT_INTERVAL;
    
    // Clear reserved space
    memset(meta.reserved, 0, sizeof(meta.reserved));
    
    // Write metadata to EEPROM
    write_metadata(&meta);
    
    return 1;
}

/* Logger_IsInitialized - Check if buffer is initialized
 * 
 * MECHANISM: Read magic number from EEPROM
 * SOURCE: Standard validation technique
 */
uint8_t Logger_IsInitialized(void)
{
    uint32_t magic;
    
    // Read magic number from EEPROM
    AT24C256_ReadBytes(LOGGER_METADATA_START, (uint8_t*)&magic, sizeof(magic));
    
    return (magic == LOGGER_MAGIC);
}

/* Logger_AddRecord - Add a temperature record to circular buffer
 * 
 * CIRCULAR BUFFER ALGORITHM:
 * 1. Calculate write address from write pointer
 * 2. Write record to EEPROM
 * 3. Increment write pointer
 * 4. If pointer exceeds capacity, wrap to 0 (circular!)
 * 5. Update record count (saturates at capacity)
 * 6. Save metadata
 * 
 * SOURCE: Classic circular buffer implementation
 */
void Logger_AddRecord(uint32_t timestamp, float temperature)
{
    LoggerMetadata meta;
    TempRecord record;
    uint32_t capacity;
    
    // Read current metadata
    read_metadata(&meta);
    
    // Validate initialization
    if(meta.magic != LOGGER_MAGIC) {
        // Not initialized - initialize now
        Logger_Init();
        read_metadata(&meta);
    }
    
    // Create record
    record.timestamp = timestamp;
    record.temperature = temperature;
    
    // Calculate write address
    // write_ptr is an offset from DATA_START in records (not bytes)
    uint32_t write_address = LOGGER_DATA_START + (meta.write_ptr * sizeof(TempRecord));
    
    // Write record to EEPROM
    AT24C256_WritePage(write_address, (uint8_t*)&record, sizeof(TempRecord));
    
    // Update write pointer (circular wrap-around)
    capacity = Logger_GetCapacity();
    meta.write_ptr = (meta.write_ptr + 1) % capacity;
    
    // Update record count (saturate at capacity)
    if(meta.record_count < capacity) {
        meta.record_count++;
    }
    
    // Save updated metadata
    write_metadata(&meta);
}

/* Logger_GetRecord - Retrieve a record by index
 * 
 * INDEX MAPPING:
 * - Index 0 = oldest record
 * - Index (count-1) = newest record
 * 
 * CIRCULAR BUFFER ADDRESS CALCULATION:
 * If buffer not full:
 *   - Physical address = index (linear)
 * If buffer full (wrapped):
 *   - Oldest record at write_ptr
 *   - Physical address = (write_ptr + index) % capacity
 * 
 * SOURCE: Standard circular buffer indexing
 */
uint8_t Logger_GetRecord(uint32_t index, TempRecord *record)
{
    LoggerMetadata meta;
    uint32_t capacity;
    uint32_t physical_index;
    uint32_t read_address;
    
    // Read metadata
    read_metadata(&meta);
    
    // Validate index
    if(index >= meta.record_count) {
        return 0;  // Index out of range
    }
    
    capacity = Logger_GetCapacity();
    
    // Calculate physical index in circular buffer
    if(meta.record_count < capacity) {
        // Buffer not full - linear addressing
        physical_index = index;
    } else {
        // Buffer full - circular addressing
        // Oldest record is at write_ptr, newest is at write_ptr-1
        physical_index = (meta.write_ptr + index) % capacity;
    }
    
    // Calculate EEPROM address
    read_address = LOGGER_DATA_START + (physical_index * sizeof(TempRecord));
    
    // Read record from EEPROM
    AT24C256_ReadBytes(read_address, (uint8_t*)record, sizeof(TempRecord));
    
    return 1;
}

/* Logger_GetOldestRecord - Get oldest record (index 0) */
uint8_t Logger_GetOldestRecord(TempRecord *record)
{
    return Logger_GetRecord(0, record);
}

/* Logger_GetNewestRecord - Get newest record (index count-1) */
uint8_t Logger_GetNewestRecord(TempRecord *record)
{
    LoggerMetadata meta;
    read_metadata(&meta);
    
    if(meta.record_count == 0) {
        return 0;  // No records
    }
    
    return Logger_GetRecord(meta.record_count - 1, record);
}

/* Logger_GetStats - Calculate buffer statistics */
void Logger_GetStats(LoggerStats *stats)
{
    LoggerMetadata meta;
    TempRecord oldest, newest;
    
    read_metadata(&meta);
    
    stats->capacity = Logger_GetCapacity();
    stats->total_records = meta.record_count;
    stats->is_full = (meta.record_count >= stats->capacity) ? 1 : 0;
    
    // Get timestamps of oldest and newest records
    if(meta.record_count > 0) {
        Logger_GetOldestRecord(&oldest);
        Logger_GetNewestRecord(&newest);
        
        stats->oldest_timestamp = oldest.timestamp;
        stats->newest_timestamp = newest.timestamp;
    } else {
        stats->oldest_timestamp = 0;
        stats->newest_timestamp = 0;
    }
}

/* Logger_Clear - Reset buffer without erasing EEPROM
 * 
 * DESIGN DECISION: Reset pointers only
 * SOURCE: Arbitrary - faster, less wear
 * TRADEOFF: Old data still in EEPROM until overwritten
 */
void Logger_Clear(void)
{
    LoggerMetadata meta;
    
    read_metadata(&meta);
    
    // Reset pointers and count
    meta.write_ptr = 0;
    meta.record_count = 0;
    
    // Keep magic and sample_interval
    
    write_metadata(&meta);
}

/* Logger_SetSampleInterval - Configure sampling rate */
void Logger_SetSampleInterval(uint32_t interval)
{
    LoggerMetadata meta;
    
    read_metadata(&meta);
    meta.sample_interval = interval;
    write_metadata(&meta);
}

/* Logger_GetSampleInterval - Get current sampling rate */
uint32_t Logger_GetSampleInterval(void)
{
    LoggerMetadata meta;
    
    read_metadata(&meta);
    return meta.sample_interval;
}

/* Logger_GetCapacity - Calculate maximum records
 * 
 * CALCULATION:
 * - Available space = 32,512 bytes (32KB - 256 metadata)
 * - Record size = 8 bytes
 * - Capacity = 32,512 / 8 = 4,064 records
 * 
 * SOURCE: Hardware constraint
 */
uint32_t Logger_GetCapacity(void)
{
    return LOGGER_DATA_SIZE / sizeof(TempRecord);
}

/* Helper: Write metadata to EEPROM */
static void write_metadata(LoggerMetadata *meta)
{
    AT24C256_WritePage(LOGGER_METADATA_START, (uint8_t*)meta, sizeof(LoggerMetadata));
}

/* Helper: Read metadata from EEPROM */
static void read_metadata(LoggerMetadata *meta)
{
    AT24C256_ReadBytes(LOGGER_METADATA_START, (uint8_t*)meta, sizeof(LoggerMetadata));
}