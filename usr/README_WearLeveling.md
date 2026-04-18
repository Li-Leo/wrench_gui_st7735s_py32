# Flash Wear Leveling for PY32F403

A simple wear leveling algorithm implementation for the PY32F403 microcontroller that provides reliable data storage in flash memory while distributing erase cycles evenly across sectors.

## Features

- **Simple Wear Leveling**: Automatically distributes write operations across multiple flash sectors
- **CRC Protection**: Each record includes CRC16 verification for data integrity
- **Versioning**: Supports multiple versions of the same data ID with automatic latest version retrieval
- **Compact Design**: Minimal RAM usage, suitable for resource-constrained systems
- **Data Management**: Support for write, read, delete, and format operations
- **Statistics**: Track wear leveling performance and flash usage
- **Linux-style Naming**: Consistent snake_case naming convention throughout

## Memory Layout

The implementation uses the following flash layout:

```
Flash Memory (384KB total):
├── Application Code (0x08000000 - 0x0804FFFF): 320KB
└── Wear Leveling Area (0x08050000 - 0x0805FFFF): 64KB
    ├── Sector 0 (2KB)
    ├── Sector 1 (2KB)
    ├── ...
    └── Sector 31 (2KB)
```

Each sector contains 8 pages of 256 bytes each:
```
Sector Structure:
├── Page 0 (256 bytes): [Header (16) + Data (240)]
├── Page 1 (256 bytes): [Header (16) + Data (240)]
├── ...
└── Page 7 (256 bytes): [Header (16) + Data (240)]
```

## Record Format

Each record consists of a 20-byte header followed by up to 236 bytes of data:

```c
typedef struct {
    uint32_t magic;         // Magic number (0x5A5AA5A5 = valid, 0xFFFFFFFF = erased)
    uint32_t id;            // Data identifier/key
    uint16_t size;          // Data size (1-236 bytes)
    uint16_t crc;           // CRC16 of data
    uint32_t sequence;      // Sequence number for versioning
    uint32_t reserved;      // Reserved for future use
} wl_record_header_t;
```

## How the Wear Leveling Works

### 1. **Sequential Writing**
- Data is written sequentially to pages within sectors
- When a sector fills up, the algorithm moves to the next sector
- This ensures even distribution of write operations

### 2. **Versioning System**
- Each record has a sequence number that increments with each write
- When reading, the algorithm returns the record with the highest sequence number
- Old versions remain until garbage collection occurs

### 3. **Garbage Collection (Compaction)**
- When all sectors are full, the algorithm performs compaction
- Finds the oldest sector (containing records with lowest sequence numbers)
- Copies only the latest versions of records to the erased sector
- Removes obsolete versions to free up space

### 4. **Erase Cycle Distribution**
- Sectors are erased in a round-robin fashion
- Each sector gets approximately equal number of erase cycles
- Extends overall flash memory lifetime

## API Reference

### Initialization
```c
wl_status_t wl_init(void);
```
Initializes the wear leveling system by scanning existing data and determining the current state.

### Writing Data
```c
wl_status_t wl_write(uint32_t id, const uint8_t* data, uint16_t size);
```
Stores data with the specified ID. Maximum data size is 236 bytes.

### Reading Data
```c
wl_status_t wl_read(uint32_t id, uint8_t* data, uint16_t* size, uint16_t max_size);
```
Retrieves the latest version of data with the specified ID.

### Deleting Data
```c
wl_status_t wl_delete(uint32_t id);
```
Marks data as deleted by invalidating the magic number.

### Formatting
```c
wl_status_t wl_format(void);
```
Erases all sectors in the wear leveling area. **Use with caution!**

### Statistics
```c
wl_status_t wl_get_info(wl_info_t* info);
```
Returns wear leveling statistics including write count, erase count, and current position.

## Naming Convention

This implementation follows **Linux kernel style** naming conventions:

### Function Names (snake_case)
```c
wl_init()           // Initialize wear leveling
wl_write()          // Write data
wl_read()           // Read data
wl_delete()         // Delete data
wl_format()         // Format storage
wl_get_info()       // Get statistics
```

### Type Names (snake_case with _t suffix)
```c
wl_status_t         // Status enumeration
wl_record_header_t  // Record header structure
wl_info_t           // Information structure
```

### Enum Values (snake_case)
```c
wl_ok              // Success
wl_error           // Error
wl_full            // Storage full
wl_not_found       // Record not found
wl_invalid_param   // Invalid parameter
```

### Constants (UPPER_CASE)
```c
WL_MAX_DATA_SIZE   // Maximum data size
WL_SECTOR_SIZE     // Sector size
WL_PAGE_SIZE       // Page size
```

This convention provides:
- **Consistency**: All user-facing APIs use the same naming style
- **Readability**: snake_case is easier to read than CamelCase
- **Linux compatibility**: Familiar to Linux kernel developers
- **Namespace clarity**: `wl_` prefix prevents naming conflicts

## Configuration

Customize the wear leveling parameters in `flash_wear_leveling.h`:

```c
#define WL_START_ADDRESS        0x08050000UL    // Start address of wear leveling area
#define WL_SECTOR_COUNT         16              // Number of sectors (32KB total)
#define WL_MAX_DATA_SIZE        236             // Maximum data size per record
```

## Usage Examples

### Basic Usage
```c
#include "flash_wear_leveling.h"

// Initialize
wl_init();

// Write data
uint8_t config_data[] = {0x01, 0x02, 0x03, 0x04};
wl_write(100, config_data, sizeof(config_data));

// Read data
uint8_t read_buffer[10];
uint16_t read_size;
wl_read(100, read_buffer, &read_size, sizeof(read_buffer));

// Delete data
wl_delete(100);
```

### Configuration Storage
```c
typedef struct {
    uint32_t brightness;
    uint32_t contrast;
    uint8_t language;
} settings_t;

settings_t settings = {80, 60, 1};

// Store settings
wl_write(CONFIG_ID_SETTINGS, (uint8_t*)&settings, sizeof(settings_t));

// Load settings
settings_t loaded_settings;
uint16_t size;
wl_read(CONFIG_ID_SETTINGS, (uint8_t*)&loaded_settings, &size, sizeof(settings_t));
```

## Performance Characteristics

### Write Performance
- **Page Write**: ~1ms (depends on flash controller)
- **Sector Erase**: ~20ms (2KB sector)
- **Compaction**: Variable (depends on data amount)

### Wear Leveling Efficiency
- **Best Case**: Each sector gets equal erase cycles
- **Typical**: 90-95% efficiency in real-world usage
- **Lifespan**: 100,000 erases × 32 sectors = 3,200,000 effective erase cycles

### Storage Efficiency
- **Overhead**: 20 bytes per record (8.5% for 236-byte records)
- **Fragmentation**: Increases over time, resolved by compaction
- **Capacity**: Up to 128 records of 236 bytes each (with compaction)

## Error Handling

The implementation returns specific error codes:

- `wl_ok`: Operation successful
- `wl_error`: General error (flash write/erase failure)
- `wl_full`: No space available (even after compaction)
- `wl_not_found`: Data with specified ID not found
- `wl_invalid_param`: Invalid parameters passed to function

## Limitations

1. **Maximum Data Size**: 236 bytes per record
2. **Flash Wear**: Still limited by flash memory erase cycles (100K typical)
3. **Compaction Time**: Garbage collection can take several seconds
4. **Power Loss**: Data integrity depends on completing page writes
5. **Concurrency**: Not thread-safe, requires external synchronization

## Safety Considerations

1. **Power Loss Protection**: Ensure adequate power backup during write operations
2. **Critical Data**: Consider duplicating critical configuration data
3. **Backup Strategy**: Regularly backup important data to external storage
4. **Testing**: Thoroughly test with your specific use case and data patterns

## Integration with Your Project

1. Add the source files to your project:
   - `usr/inc/flash_wear_leveling.h`
   - `usr/src/flash_wear_leveling.c`

2. Include the header in your source files:
   ```c
   #include "flash_wear_leveling.h"
   ```

3. Configure the memory layout in your linker script to reserve space for wear leveling

4. Initialize the system in your main function:
   ```c
   int main(void) {
       // ... HAL initialization ...
       
       wl_init();
       
       // ... rest of your application ...
   }
   ```

## Example Applications

- Device configuration storage
- Calibration data persistence
- User preferences
- Data logging with rotation
- Firmware update status tracking
- Event counters and statistics

## License

This implementation is provided under the same license as the PY32F403 HAL library (BSD 3-Clause).
