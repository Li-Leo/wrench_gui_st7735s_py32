/**
  ******************************************************************************
  * @file    flash_wear_leveling.h
  * @brief   Header file for flash wear leveling module
  ******************************************************************************
  */

#ifndef __FLASH_WEAR_LEVELING_H
#define __FLASH_WEAR_LEVELING_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "py32f4xx_hal.h"

/* Exported constants --------------------------------------------------------*/
#define WL_MAX_DATA_SIZE        236         /*!< Maximum data size per record (256 - 20 bytes header) */
#define WL_SECTOR_SIZE          FLASH_SECTOR_SIZE  /*!< Use flash sector as wear leveling unit (2KB) */
#define WL_PAGE_SIZE            FLASH_PAGE_SIZE    /*!< Flash page size (256 bytes) */
#define WL_PAGES_PER_SECTOR     (WL_SECTOR_SIZE / WL_PAGE_SIZE)  /*!< 8 pages per sector */

/* Configuration - User should define these addresses */
#ifndef WL_START_ADDRESS
#define WL_START_ADDRESS        0x08050000UL    /*!< Start of wear leveling area (384KB from start) */
#endif

#ifndef WL_SECTOR_COUNT
#define WL_SECTOR_COUNT         32              /*!< Number of sectors for wear leveling (32KB total) */
#endif

#define WL_END_ADDRESS          (WL_START_ADDRESS + (WL_SECTOR_COUNT * WL_SECTOR_SIZE) - 1)

/* Record header structure */
#define WL_RECORD_HEADER_SIZE   20
#define WL_MAGIC_VALID          0x5A5AA5A5UL    /*!< Valid record magic number */
#define WL_MAGIC_ERASED         0xFFFFFFFFUL    /*!< Erased flash pattern */
#define WL_MAGIC_DELETED        0x5A5AA5A4UL    /*!< Deleted record (can be programmed from valid) */

/* Exported types ------------------------------------------------------------*/
typedef enum {
    wl_ok = 0,
    wl_error,
    wl_full,
    wl_not_found,
    wl_invalid_param
} wl_status_t;

typedef struct {
    uint32_t magic;         /*!< Magic number to identify valid record */
    uint32_t id;            /*!< Data ID/key */
    uint16_t size;          /*!< Data size */
    uint16_t crc;           /*!< CRC16 of data */
    uint32_t sequence;      /*!< Sequence number for wear leveling */
    uint32_t reserved;      /*!< Reserved for future use */
} wl_record_header_t;

typedef struct {
    uint32_t total_writes;      /*!< Total number of write operations */
    uint32_t sector_erases;     /*!< Total number of sector erases */
    uint16_t current_sector;    /*!< Currently active sector */
    uint16_t next_page;         /*!< Next available page in current sector */
    uint32_t sequence_counter;  /*!< Global sequence counter */
} wl_info_t;

/* Exported functions --------------------------------------------------------*/
wl_status_t wl_init(void);
wl_status_t wl_write(uint32_t id, const uint8_t* data, uint16_t size);
wl_status_t wl_read(uint32_t id, uint8_t* data, uint16_t* size, uint16_t max_size);
wl_status_t wl_delete(uint32_t id);
wl_status_t wl_delete_all(uint32_t id);
wl_status_t wl_format(void);
wl_status_t wl_get_info(wl_info_t* info);

/* Private functions ---------------------------------------------------------*/
wl_status_t wl_find_record(uint32_t id, uint32_t* address, wl_record_header_t* header);
wl_status_t wl_find_free_page(uint32_t* address);
wl_status_t wl_erase_sector(uint16_t sector_index);
wl_status_t wl_compact_data(void);
uint16_t wl_calculate_crc16(const uint8_t* data, uint16_t length);
HAL_StatusTypeDef wl_flash_write(uint32_t address, const uint8_t* data, uint16_t size);
HAL_StatusTypeDef wl_flash_write_word(uint32_t address, uint32_t data);
HAL_StatusTypeDef wl_flash_read(uint32_t address, uint8_t* data, uint16_t size);

#ifdef __cplusplus
}
#endif

#endif /* __FLASH_WEAR_LEVELING_H */
