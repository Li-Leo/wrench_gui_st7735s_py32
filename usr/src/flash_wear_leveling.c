/**
  ******************************************************************************
  * @file    flash_wear_leveling.c
  * @brief   Flash wear leveling implementation
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private variables ---------------------------------------------------------*/
 wl_info_t wl_info = {0};
static uint8_t wl_initialized = 0;

/* Private function prototypes -----------------------------------------------*/
static void wl_scan_flash(void);
static uint16_t wl_find_oldest_sector(void);

/**
  * @brief  Initialize the wear leveling system
  * @retval wl_status_t status
  */
wl_status_t wl_init(void)
{
    if (wl_initialized) {
        return wl_ok;
    }
    
    /* Initialize info structure */
    memset(&wl_info, 0, sizeof(wl_info_t));
    
    /* Scan flash to find current state */
    wl_scan_flash();
    
    wl_initialized = 1;
    return wl_ok;
}

/**
  * @brief  Write data to flash with wear leveling
  * @param  id: Data identifier
  * @param  data: Pointer to data buffer
  * @param  size: Size of data (max WL_MAX_DATA_SIZE)
  * @retval wl_status_t status
  */
wl_status_t wl_write(uint32_t id, const uint8_t* data, uint16_t size)
{
    wl_record_header_t header;
    uint32_t write_address;
    uint8_t page_buffer[WL_PAGE_SIZE];
    
    if (!wl_initialized || data == NULL || size == 0 || size > WL_MAX_DATA_SIZE) {
        return wl_invalid_param;
    }
    
    /* Find free page for writing */
    if (wl_find_free_page(&write_address) != wl_ok) {
        /* Try to compact data and find space */
        if (wl_compact_data() != wl_ok) {
            return wl_full;
        }
        if (wl_find_free_page(&write_address) != wl_ok) {
            return wl_full;
        }
    }
    
    /* Prepare record header */
    header.magic = WL_MAGIC_VALID;
    header.id = id;
    header.size = size;
    header.crc = wl_calculate_crc16(data, size);
    header.sequence = ++wl_info.sequence_counter;
    header.reserved = 0;
    
    /* Prepare page buffer */
    memset(page_buffer, 0xFF, WL_PAGE_SIZE);
    memcpy(page_buffer, &header, WL_RECORD_HEADER_SIZE);
    memcpy(page_buffer + WL_RECORD_HEADER_SIZE, data, size);
    
    /* Write to flash */
    if (wl_flash_write(write_address, page_buffer, WL_PAGE_SIZE) != HAL_OK) {
        return wl_error;
    }
    
    wl_info.total_writes++;
    wl_info.next_page++;
    
    /* Check if we need to move to next sector */
    if (wl_info.next_page >= WL_PAGES_PER_SECTOR) {
        wl_info.current_sector = (wl_info.current_sector + 1) % WL_SECTOR_COUNT;
        wl_info.next_page = 0;
        
        /* Check if new sector is already erased, if not, try to find free space */
        uint32_t check_addr = WL_START_ADDRESS + (wl_info.current_sector * WL_SECTOR_SIZE);
        uint32_t magic;
        
        if (wl_flash_read(check_addr, (uint8_t*)&magic, sizeof(uint32_t)) == HAL_OK) {
            if (magic != WL_MAGIC_ERASED) {
                /* Sector has data, try to find a free sector instead */
                uint8_t found_free_sector = 0;
                for (uint16_t i = 0; i < WL_SECTOR_COUNT; i++) {
                    uint16_t test_sector = (wl_info.current_sector + i) % WL_SECTOR_COUNT;
                    uint32_t test_addr = WL_START_ADDRESS + (test_sector * WL_SECTOR_SIZE);
                    
                    if (wl_flash_read(test_addr, (uint8_t*)&magic, sizeof(uint32_t)) == HAL_OK && 
                        magic == WL_MAGIC_ERASED) {
                        wl_info.current_sector = test_sector;
                        found_free_sector = 1;
                        break;
                    }
                }
                
                /* If no free sector found, trigger garbage collection */
                if (!found_free_sector) {
                    wl_compact_data();
                }
            }
        }
    }
    
    return wl_ok;
}

/**
  * @brief  Read data from flash
  * @param  id: Data identifier
  * @param  data: Pointer to data buffer
  * @param  size: Pointer to store actual data size
  * @param  max_size: Maximum size of data buffer
  * @retval wl_status_t status
  */
wl_status_t wl_read(uint32_t id, uint8_t* data, uint16_t* size, uint16_t max_size)
{
    uint32_t record_address;
    wl_record_header_t header;
    uint16_t calculated_crc;
    
    if (!wl_initialized || data == NULL || size == NULL) {
        return wl_invalid_param;
    }
    
    /* Find the record */
    if (wl_find_record(id, &record_address, &header) != wl_ok) {
        return wl_not_found;
    }
    
    /* Check buffer size */
    if (header.size > max_size) {
        return wl_invalid_param;
    }
    
    /* Read data */
    if (wl_flash_read(record_address + WL_RECORD_HEADER_SIZE, data, header.size) != HAL_OK) {
        return wl_error;
    }
    
    /* Verify CRC */
    calculated_crc = wl_calculate_crc16(data, header.size);
    if (calculated_crc != header.crc) {
        return wl_error;
    }
    
    *size = header.size;
    return wl_ok;
}

/**
  * @brief  Delete data by marking it as invalid
  * @param  id: Data identifier
  * @retval wl_status_t status
  */
wl_status_t wl_delete(uint32_t id)
{
    uint32_t record_address;
    wl_record_header_t header;
    
    if (!wl_initialized) {
        return wl_invalid_param;
    }
    
    /* Find the record */
    if (wl_find_record(id, &record_address, &header) != wl_ok) {
        return wl_not_found;
    }
    
    /* Instead of trying to write zeros, mark as deleted by clearing specific bits
       in the magic field that can be programmed (1->0 transition) */
    if (wl_flash_write_word(record_address, WL_MAGIC_DELETED) != HAL_OK) {
        return wl_error;
    }
    
    return wl_ok;
}

/**
  * @brief  Delete all versions of data with the same ID
  * @param  id: Data identifier
  * @retval wl_status_t status
  */
wl_status_t wl_delete_all(uint32_t id)
{
    uint32_t current_addr;
    wl_record_header_t temp_header;
//    uint32_t invalid_magic = 0x00000000;
    uint16_t deleted_count = 0;
    
    if (!wl_initialized) {
        return wl_invalid_param;
    }
    
    /* Scan all sectors for records with matching ID */
    for (uint16_t sector = 0; sector < WL_SECTOR_COUNT; sector++) {
        current_addr = WL_START_ADDRESS + (sector * WL_SECTOR_SIZE);
        
        /* Scan all pages in sector */
        for (uint16_t page = 0; page < WL_PAGES_PER_SECTOR; page++) {
            if (wl_flash_read(current_addr, (uint8_t*)&temp_header, WL_RECORD_HEADER_SIZE) != HAL_OK) {
                current_addr += WL_PAGE_SIZE;
                continue;
            }
            
            /* Check if page is erased */
            if (temp_header.magic == WL_MAGIC_ERASED) {
                break; /* Rest of sector is erased */
            }
            
            /* Check if record is valid and matches ID */
            if (temp_header.magic == WL_MAGIC_VALID && temp_header.id == id) {
                /* Mark this version as deleted */
                if (wl_flash_write_word(current_addr, WL_MAGIC_DELETED) == HAL_OK) {
                    deleted_count++;
                }
            }
            
            current_addr += WL_PAGE_SIZE;
        }
    }
    
    if (deleted_count > 0) {
        return wl_ok;
    }
    
    return wl_not_found;
}

/**
  * @brief  Format the entire wear leveling area
  * @retval wl_status_t status
  */
wl_status_t wl_format(void)
{
    FLASH_EraseInitTypeDef erase_init;
    uint32_t page_error;
    HAL_StatusTypeDef status;
    
    /* Unlock flash */
    HAL_FLASH_Unlock();
    
    /* Erase all sectors */
    erase_init.TypeErase = FLASH_TYPEERASE_SECTORERASE;
    erase_init.NbSectors = WL_SECTOR_COUNT;
    
    for (uint16_t i = 0; i < WL_SECTOR_COUNT; i++) {
        erase_init.SectorAddress = WL_START_ADDRESS + (i * WL_SECTOR_SIZE);
        status = HAL_FLASH_Erase(&erase_init, &page_error);
        if (status != HAL_OK) {
            HAL_FLASH_Lock();
            return wl_error;
        }
    }
    
    /* Lock flash */
    HAL_FLASH_Lock();
    
    /* Reset info structure */
    memset(&wl_info, 0, sizeof(wl_info_t));
    wl_info.sector_erases = WL_SECTOR_COUNT;
    
    return wl_ok;
}

/**
  * @brief  Get wear leveling information
  * @param  info: Pointer to info structure
  * @retval wl_status_t status
  */
wl_status_t wl_get_info(wl_info_t* info)
{
    if (!wl_initialized || info == NULL) {
        return wl_invalid_param;
    }
    
    memcpy(info, &wl_info, sizeof(wl_info_t));
    return wl_ok;
}

/**
  * @brief  Find record with given ID (returns the latest version)
  * @param  id: Data identifier
  * @param  address: Pointer to store record address
  * @param  header: Pointer to store record header
  * @retval wl_status_t status
  */
wl_status_t wl_find_record(uint32_t id, uint32_t* address, wl_record_header_t* header)
{
    uint32_t current_addr;
    wl_record_header_t temp_header;
    uint32_t latest_sequence = 0;
    uint32_t found_address = 0;
    uint8_t found = 0;
    
    /* Scan all sectors for the record */
    for (uint16_t sector = 0; sector < WL_SECTOR_COUNT; sector++) {
        current_addr = WL_START_ADDRESS + (sector * WL_SECTOR_SIZE);
        
        /* Scan all pages in sector */
        for (uint16_t page = 0; page < WL_PAGES_PER_SECTOR; page++) {
            if (wl_flash_read(current_addr, (uint8_t*)&temp_header, WL_RECORD_HEADER_SIZE) != HAL_OK) {
                current_addr += WL_PAGE_SIZE;
                continue;
            }
            
            /* Check if page is erased */
            if (temp_header.magic == WL_MAGIC_ERASED) {
                break; /* Rest of sector is erased */
            }
            
            /* Check if record is valid and matches ID */
            if (temp_header.magic == WL_MAGIC_VALID && temp_header.id == id) {
                if (!found || temp_header.sequence > latest_sequence) {
                    latest_sequence = temp_header.sequence;
                    found_address = current_addr;
                    memcpy(header, &temp_header, WL_RECORD_HEADER_SIZE);
                    found = 1;
                }
            }
            
            current_addr += WL_PAGE_SIZE;
        }
    }
    
    if (found) {
        *address = found_address;
        return wl_ok;
    }
    
    return wl_not_found;
}

/**
  * @brief  Find free page for writing
  * @param  address: Pointer to store free page address
  * @retval wl_status_t status
  */
wl_status_t wl_find_free_page(uint32_t* address)
{
    uint32_t check_addr;
    uint32_t magic;
    
    /* Calculate current page address */
    check_addr = WL_START_ADDRESS + (wl_info.current_sector * WL_SECTOR_SIZE) + 
                 (wl_info.next_page * WL_PAGE_SIZE);
    
    /* Check if current page is free */
    if (wl_flash_read(check_addr, (uint8_t*)&magic, sizeof(uint32_t)) == HAL_OK) {
        if (magic == WL_MAGIC_ERASED) {
            *address = check_addr;
            return wl_ok;
        }
    }
    
    /* Current page is not free, try to find free space */
    for (uint16_t sector = 0; sector < WL_SECTOR_COUNT; sector++) {
        uint16_t sector_idx = (wl_info.current_sector + sector) % WL_SECTOR_COUNT;
        
        for (uint16_t page = 0; page < WL_PAGES_PER_SECTOR; page++) {
            check_addr = WL_START_ADDRESS + (sector_idx * WL_SECTOR_SIZE) + (page * WL_PAGE_SIZE);
            
            if (wl_flash_read(check_addr, (uint8_t*)&magic, sizeof(uint32_t)) == HAL_OK) {
                if (magic == WL_MAGIC_ERASED) {
                    wl_info.current_sector = sector_idx;
                    wl_info.next_page = page;
                    *address = check_addr;
                    return wl_ok;
                }
            }
        }
    }
    
    return wl_full;
}

/**
  * @brief  Erase specified sector
  * @param  sector_index: Sector index to erase
  * @retval wl_status_t status
  */
wl_status_t wl_erase_sector(uint16_t sector_index)
{
    FLASH_EraseInitTypeDef erase_init;
    uint32_t page_error;
    HAL_StatusTypeDef status;
    
    if (sector_index >= WL_SECTOR_COUNT) {
        return wl_invalid_param;
    }
    
    /* Unlock flash */
    HAL_FLASH_Unlock();
    
    /* Setup erase operation */
    erase_init.TypeErase = FLASH_TYPEERASE_SECTORERASE;
    erase_init.SectorAddress = WL_START_ADDRESS + (sector_index * WL_SECTOR_SIZE);
    erase_init.NbSectors = 1;
    
    /* Perform erase */
    status = HAL_FLASH_Erase(&erase_init, &page_error);
    
    /* Lock flash */
    HAL_FLASH_Lock();
    
    if (status == HAL_OK) {
        wl_info.sector_erases++;
        return wl_ok;
    }
    
    return wl_error;
}

/**
  * @brief  Compact data by copying valid records to new sector
  * @retval wl_status_t status
  */
wl_status_t wl_compact_data(void)
{
    uint16_t oldest_sector = wl_find_oldest_sector();
    uint32_t src_addr, dst_addr;
    wl_record_header_t header;
    uint8_t page_buffer[WL_PAGE_SIZE];
    uint8_t data_buffer[WL_MAX_DATA_SIZE];
    uint16_t dst_page = 0;
    uint16_t records_moved = 0;
    uint8_t used_dest_sectors[WL_SECTOR_COUNT];
    
    /* Step 1: Build a map of ALL latest records BEFORE any sector modification */
    typedef struct {
        uint32_t id;
        uint32_t address;
        uint32_t sequence;
        uint8_t valid;
        uint8_t copied;
    } latest_record_t;

    typedef struct {
        uint32_t address;
        wl_record_header_t header;
        uint8_t data[WL_MAX_DATA_SIZE];
        uint8_t valid;
    } backup_record_t;
    
    latest_record_t latest_records[128]; // Support up to 128 unique IDs
    backup_record_t backup_records[WL_PAGES_PER_SECTOR];
    uint16_t record_count = 0;
    uint16_t backup_count = 0;
    uint16_t current_dst_sector = oldest_sector;

    memset(latest_records, 0, sizeof(latest_records));
    memset(backup_records, 0, sizeof(backup_records));
    memset(used_dest_sectors, 0, sizeof(used_dest_sectors));
    
    /* Scan ALL sectors to find latest version of each ID */
    for (uint16_t sector = 0; sector < WL_SECTOR_COUNT; sector++) {
        src_addr = WL_START_ADDRESS + (sector * WL_SECTOR_SIZE);
        
        for (uint16_t page = 0; page < WL_PAGES_PER_SECTOR; page++) {
            if (wl_flash_read(src_addr, (uint8_t*)&header, WL_RECORD_HEADER_SIZE) != HAL_OK) {
                src_addr += WL_PAGE_SIZE;
                continue;
            }
            
            /* Skip erased or invalid pages */
            if (header.magic != WL_MAGIC_VALID) {
                src_addr += WL_PAGE_SIZE;
                continue;
            }
            
            /* Check if we already have this ID in our map */
            uint8_t found = 0;
            for (uint16_t i = 0; i < record_count; i++) {
                if (latest_records[i].id == header.id) {
                    /* Update if this version is newer */
                    if (header.sequence > latest_records[i].sequence) {
                        latest_records[i].address = src_addr;
                        latest_records[i].sequence = header.sequence;
                    }
                    found = 1;
                    break;
                }
            }
            
            /* Add new ID if not found and we have space */
            if (!found && record_count < 128) {
                latest_records[record_count].id = header.id;
                latest_records[record_count].address = src_addr;
                latest_records[record_count].sequence = header.sequence;
                latest_records[record_count].valid = 1;
                latest_records[record_count].copied = 0;
                record_count++;
            }
            
            src_addr += WL_PAGE_SIZE;
        }
    }

    if (record_count == 0) {
        if (wl_erase_sector(oldest_sector) != wl_ok) {
            return wl_error;
        }
        wl_info.current_sector = oldest_sector;
        wl_info.next_page = 0;
        return wl_ok;
    }

    /* Back up latest records that live in the first sector selected for erase. */
    for (uint16_t i = 0; i < record_count; i++) {
        uint32_t record_sector;

        if (!latest_records[i].valid) {
            continue;
        }

        record_sector = (latest_records[i].address - WL_START_ADDRESS) / WL_SECTOR_SIZE;
        if (record_sector != oldest_sector) {
            continue;
        }

        if (backup_count >= WL_PAGES_PER_SECTOR) {
            return wl_full;
        }

        if (wl_flash_read(latest_records[i].address,
                          (uint8_t*)&backup_records[backup_count].header,
                          WL_RECORD_HEADER_SIZE) != HAL_OK) {
            return wl_error;
        }

        if (backup_records[backup_count].header.size > WL_MAX_DATA_SIZE) {
            return wl_error;
        }

        if (wl_flash_read(latest_records[i].address + WL_RECORD_HEADER_SIZE,
                          backup_records[backup_count].data,
                          backup_records[backup_count].header.size) != HAL_OK) {
            return wl_error;
        }

        backup_records[backup_count].address = latest_records[i].address;
        backup_records[backup_count].valid = 1;
        backup_count++;
    }
    
    /* Step 2: Erase the oldest sector */
    if (wl_erase_sector(oldest_sector) != wl_ok) {
        return wl_error;
    }
    
    dst_addr = WL_START_ADDRESS + (oldest_sector * WL_SECTOR_SIZE);
    used_dest_sectors[oldest_sector] = 1;
    
    /* Step 3: Copy all latest records from our pre-built map.
       Records from an erased source sector are restored from the RAM backup. */
    for (uint16_t i = 0; i < record_count; i++) {
        if (!latest_records[i].valid) continue;
        
        /* Check if we have space in current erased sector */
        if (dst_page >= WL_PAGES_PER_SECTOR) {
            uint16_t next_sector = WL_SECTOR_COUNT;

            /* Pick a sector that does not contain any remaining latest record.
               If none exists, stop without erasing live data. */
            for (uint16_t sector = 0; sector < WL_SECTOR_COUNT; sector++) {
                uint8_t sector_safe_to_erase = 1;

                if (used_dest_sectors[sector]) {
                    continue;
                }

                for (uint16_t j = i; j < record_count; j++) {
                    uint32_t remaining_sector;

                    if (!latest_records[j].valid || latest_records[j].copied) {
                        continue;
                    }

                    remaining_sector = (latest_records[j].address - WL_START_ADDRESS) / WL_SECTOR_SIZE;
                    if (remaining_sector == sector) {
                        sector_safe_to_erase = 0;
                        break;
                    }
                }

                if (sector_safe_to_erase) {
                    next_sector = sector;
                    break;
                }
            }
            
            if (next_sector >= WL_SECTOR_COUNT) {
                return wl_full;
            }

            if (wl_erase_sector(next_sector) != wl_ok) {
                return wl_error;
            }
            
            /* Switch to new erased sector */
            current_dst_sector = next_sector;
            dst_addr = WL_START_ADDRESS + (current_dst_sector * WL_SECTOR_SIZE);
            dst_page = 0;
            used_dest_sectors[current_dst_sector] = 1;
        }
        
        {
            uint8_t read_from_backup = 0;

            for (uint16_t backup_idx = 0; backup_idx < backup_count; backup_idx++) {
                if (backup_records[backup_idx].valid &&
                    backup_records[backup_idx].address == latest_records[i].address) {
                    memcpy(&header, &backup_records[backup_idx].header, WL_RECORD_HEADER_SIZE);
                    memcpy(data_buffer, backup_records[backup_idx].data, header.size);
                    read_from_backup = 1;
                    break;
                }
            }

            if (!read_from_backup) {
                if (wl_flash_read(latest_records[i].address, (uint8_t*)&header, WL_RECORD_HEADER_SIZE) != HAL_OK) {
                    return wl_error;
                }

                if (header.size > WL_MAX_DATA_SIZE) {
                    return wl_error;
                }

                if (wl_flash_read(latest_records[i].address + WL_RECORD_HEADER_SIZE, data_buffer, header.size) != HAL_OK) {
                    return wl_error;
                }
            }

            /* Prepare new page with updated sequence */
            memset(page_buffer, 0xFF, WL_PAGE_SIZE);
            header.sequence = ++wl_info.sequence_counter;
            memcpy(page_buffer, &header, WL_RECORD_HEADER_SIZE);
            memcpy(page_buffer + WL_RECORD_HEADER_SIZE, data_buffer, header.size);

            /* Write to new location */
            uint32_t write_addr = dst_addr + (dst_page * WL_PAGE_SIZE);
            if (wl_flash_write(write_addr, page_buffer, WL_PAGE_SIZE) != HAL_OK) {
                return wl_error;
            }

            latest_records[i].copied = 1;
            dst_page++;
            records_moved++;
        }
    }
    
    /* Update current sector info */
    wl_info.current_sector = current_dst_sector;
    wl_info.next_page = dst_page;
    
    return wl_ok;
}

/**
  * @brief  Calculate CRC16 for data
  * @param  data: Pointer to data buffer
  * @param  length: Length of data
  * @retval CRC16 value
  */
uint16_t wl_calculate_crc16(const uint8_t* data, uint16_t length)
{
    uint16_t crc = 0xFFFF;
    
    for (uint16_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc = crc >> 1;
            }
        }
    }
    
    return crc;
}

/**
  * @brief  Write single word to flash (more efficient for small updates)
  * @param  address: Flash address (must be word-aligned)
  * @param  data: 32-bit data to write
  * @retval HAL_StatusTypeDef status
  */
HAL_StatusTypeDef wl_flash_write_word(uint32_t address, uint32_t data)
{
    HAL_StatusTypeDef status;
    uint8_t page_buffer[WL_PAGE_SIZE];
    uint32_t page_start = address & ~(WL_PAGE_SIZE - 1);
    uint32_t offset = address - page_start;
    
    /* Read existing page content */
    memcpy(page_buffer, (void*)page_start, WL_PAGE_SIZE);
    
    /* Update the specific word */
    *(uint32_t*)(page_buffer + offset) = data;
    
    /* Unlock flash */
    HAL_FLASH_Unlock();
    
    /* Write entire page */
    status = HAL_FLASH_PageProgram(page_start, (uint32_t*)page_buffer);
    
    /* Lock flash */
    HAL_FLASH_Lock();
    
    return status;
}

/**
  * @brief  Write data to flash
  * @param  address: Flash address
  * @param  data: Pointer to data buffer
  * @param  size: Size of data
  * @retval HAL_StatusTypeDef status
  */
HAL_StatusTypeDef wl_flash_write(uint32_t address, const uint8_t* data, uint16_t size)
{
    HAL_StatusTypeDef status;
    
    /* Unlock flash */
    HAL_FLASH_Unlock();
    
    /* Write data page by page */
    status = HAL_FLASH_PageProgram(address, (uint32_t*)data);
    
    /* Lock flash */
    HAL_FLASH_Lock();
    
    return status;
}

/**
  * @brief  Read data from flash
  * @param  address: Flash address
  * @param  data: Pointer to data buffer
  * @param  size: Size of data
  * @retval HAL_StatusTypeDef status
  */
HAL_StatusTypeDef wl_flash_read(uint32_t address, uint8_t* data, uint16_t size)
{
    memcpy(data, (void*)address, size);
    return HAL_OK;
}

/**
  * @brief  Scan flash to initialize wear leveling state
  * @retval None
  */
static void wl_scan_flash(void)
{
    uint32_t addr;
    wl_record_header_t header;
    uint32_t max_sequence = 0;
    uint16_t current_sector = 0;
    uint16_t next_page = 0;
    
    /* Scan all sectors */
    for (uint16_t sector = 0; sector < WL_SECTOR_COUNT; sector++) {
        uint16_t pages_used = 0;
        
        for (uint16_t page = 0; page < WL_PAGES_PER_SECTOR; page++) {
            addr = WL_START_ADDRESS + (sector * WL_SECTOR_SIZE) + (page * WL_PAGE_SIZE);
            
            if (wl_flash_read(addr, (uint8_t*)&header, WL_RECORD_HEADER_SIZE) == HAL_OK) {
                if (header.magic == WL_MAGIC_ERASED) {
                    break; /* Rest of sector is erased */
                }
                
                if (header.magic == WL_MAGIC_VALID) {
                    wl_info.total_writes++;
                    if (header.sequence > max_sequence) {
                        max_sequence = header.sequence;
                        current_sector = sector;
                        next_page = page + 1;
                    }
                }
                pages_used++;
            }
        }
        
        if (pages_used == WL_PAGES_PER_SECTOR) {
            wl_info.sector_erases++; /* Assume sector was fully used and erased */
        }
    }
    
    wl_info.sequence_counter = max_sequence;
    wl_info.current_sector = current_sector;
    wl_info.next_page = next_page;
    
    /* If current sector is full, move to next */
    if (wl_info.next_page >= WL_PAGES_PER_SECTOR) {
        wl_info.current_sector = (wl_info.current_sector + 1) % WL_SECTOR_COUNT;
        wl_info.next_page = 0;
    }
}

/**
  * @brief  Find oldest sector based on sequence numbers
  * @retval Sector index
  */
static uint16_t wl_find_oldest_sector(void)
{
    uint32_t min_sequence = 0xFFFFFFFF;
    uint16_t oldest_sector = 0;
    uint32_t addr;
    wl_record_header_t header;
    
    /* Find sector with oldest (minimum) sequence number */
    for (uint16_t sector = 0; sector < WL_SECTOR_COUNT; sector++) {
        uint32_t sector_min_seq = 0xFFFFFFFF;
        uint8_t has_valid_data = 0;
        
        for (uint16_t page = 0; page < WL_PAGES_PER_SECTOR; page++) {
            addr = WL_START_ADDRESS + (sector * WL_SECTOR_SIZE) + (page * WL_PAGE_SIZE);
            
            if (wl_flash_read(addr, (uint8_t*)&header, WL_RECORD_HEADER_SIZE) == HAL_OK) {
                if (header.magic == WL_MAGIC_VALID) {
                    has_valid_data = 1;
                    if (header.sequence < sector_min_seq) {
                        sector_min_seq = header.sequence;
                    }
                }
            }
        }
        
        /* If sector has valid data and older sequence, mark as oldest */
        if (has_valid_data && sector_min_seq < min_sequence) {
            min_sequence = sector_min_seq;
            oldest_sector = sector;
        }
    }
    
    return oldest_sector;
}
