#include "data_log.h"

#include "main.h"
#include "sfud.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define DATA_LOG_MAGIC_VALID      0x444C4F47UL
#define DATA_LOG_MAGIC_DELETED    0x444C4F46UL
#define DATA_LOG_RECORD_VERSION   1U

typedef struct {
    uint32_t magic;
    uint32_t record_no;
    uint32_t tick;
    int32_t target_torque;
    int32_t current_torque;
    uint16_t crc;
    uint16_t version;
    uint32_t reserved0;
    uint32_t reserved1;
} data_log_flash_record_t;

typedef char data_log_record_size_must_be_32[(sizeof(data_log_flash_record_t) == 32U) ? 1 : -1];

static sfud_flash *data_log_flash = NULL;
static uint8_t data_log_initialized = 0U;
static uint32_t data_log_count = 0U;
static uint32_t data_log_capacity = 0U;
static uint32_t data_log_next_slot = 0U;
static uint32_t data_log_next_record_no = 1U;

static uint16_t data_log_crc16_update(uint16_t crc, uint8_t data)
{
    uint8_t i;

    crc ^= data;
    for (i = 0U; i < 8U; i++) {
        if ((crc & 1U) != 0U) {
            crc = (uint16_t)((crc >> 1U) ^ 0xA001U);
        } else {
            crc = (uint16_t)(crc >> 1U);
        }
    }

    return crc;
}

static uint16_t data_log_crc16_bytes(uint16_t crc, const uint8_t *data, uint32_t len)
{
    uint32_t i;

    for (i = 0U; i < len; i++) {
        crc = data_log_crc16_update(crc, data[i]);
    }

    return crc;
}

static uint16_t data_log_calc_crc(const data_log_flash_record_t *record)
{
    uint16_t crc = 0xFFFFU;

    crc = data_log_crc16_bytes(crc, (const uint8_t *)&record->record_no, sizeof(record->record_no));
    crc = data_log_crc16_bytes(crc, (const uint8_t *)&record->tick, sizeof(record->tick));
    crc = data_log_crc16_bytes(crc, (const uint8_t *)&record->target_torque, sizeof(record->target_torque));
    crc = data_log_crc16_bytes(crc, (const uint8_t *)&record->current_torque, sizeof(record->current_torque));
    crc = data_log_crc16_bytes(crc, (const uint8_t *)&record->version, sizeof(record->version));

    return crc;
}

static uint32_t data_log_slot_addr(uint32_t slot)
{
    return slot * (uint32_t)sizeof(data_log_flash_record_t);
}

static data_log_status_t data_log_read_slot(uint32_t slot, data_log_flash_record_t *record)
{
    if (data_log_flash == NULL || record == NULL || slot >= data_log_capacity) {
        return DATA_LOG_INVALID_PARAM;
    }

    if (sfud_read(data_log_flash,
                  data_log_slot_addr(slot),
                  sizeof(data_log_flash_record_t),
                  (uint8_t *)record) != SFUD_SUCCESS) {
        return DATA_LOG_ERROR;
    }

    return DATA_LOG_OK;
}

static uint8_t data_log_is_erased_record(const data_log_flash_record_t *record)
{
    const uint8_t *bytes = (const uint8_t *)record;
    uint32_t i;

    for (i = 0U; i < sizeof(data_log_flash_record_t); i++) {
        if (bytes[i] != 0xFFU) {
            return 0U;
        }
    }

    return 1U;
}

static uint8_t data_log_is_valid_record(const data_log_flash_record_t *record)
{
    if (record->magic != DATA_LOG_MAGIC_VALID) {
        return 0U;
    }
    if (record->version != DATA_LOG_RECORD_VERSION) {
        return 0U;
    }
    if (record->crc != data_log_calc_crc(record)) {
        return 0U;
    }

    return 1U;
}

static uint8_t data_log_is_deleted_record(const data_log_flash_record_t *record)
{
    return (record->magic == DATA_LOG_MAGIC_DELETED) ? 1U : 0U;
}

static data_log_status_t data_log_require_ready(void)
{
    if (!data_log_initialized || data_log_flash == NULL || !data_log_flash->init_ok) {
        return DATA_LOG_NOT_READY;
    }

    return DATA_LOG_OK;
}

static data_log_status_t data_log_erase_all(void)
{
    uint32_t addr = 0U;
    uint32_t erase_size;

    if (data_log_flash == NULL || data_log_flash->chip.erase_gran == 0U) {
        return DATA_LOG_NOT_READY;
    }

    erase_size = data_log_flash->chip.erase_gran;
    while (addr < data_log_flash->chip.capacity) {
        uint32_t remaining = data_log_flash->chip.capacity - addr;
        uint32_t cur_size = (remaining > erase_size) ? erase_size : remaining;

        if (sfud_erase(data_log_flash, addr, cur_size) != SFUD_SUCCESS) {
            return DATA_LOG_ERROR;
        }
        addr += cur_size;
    }

    data_log_count = 0U;
    data_log_next_slot = 0U;
    data_log_next_record_no = 1U;

    return DATA_LOG_OK;
}

static data_log_status_t data_log_scan(void)
{
    uint32_t slot;
    uint32_t active_count = 0U;
    uint32_t highest_active_no = 0U;
    uint32_t first_erased_slot = data_log_capacity;
    data_log_flash_record_t record;

    for (slot = 0U; slot < data_log_capacity; slot++) {
        data_log_status_t status = data_log_read_slot(slot, &record);

        if (status != DATA_LOG_OK) {
            return status;
        }

        if (data_log_is_erased_record(&record)) {
            first_erased_slot = slot;
            break;
        }

        if (data_log_is_valid_record(&record)) {
            active_count++;
            highest_active_no = record.record_no;
        } else if (!data_log_is_deleted_record(&record)) {
            return data_log_erase_all();
        }
    }

    data_log_count = active_count;
    data_log_next_slot = first_erased_slot;
    data_log_next_record_no = highest_active_no + 1U;
    if (data_log_next_record_no == 0U) {
        data_log_next_record_no = 1U;
    }

    return DATA_LOG_OK;
}

data_log_status_t data_log_init(void)
{
    sfud_flash *flash = sfud_get_device(SFUD_SPI2_FLASH_INDEX);

    if (flash == NULL || !flash->init_ok) {
        data_log_initialized = 0U;
        return DATA_LOG_NOT_READY;
    }
    if (flash->chip.capacity < sizeof(data_log_flash_record_t) || flash->chip.erase_gran == 0U) {
        data_log_initialized = 0U;
        return DATA_LOG_ERROR;
    }

    data_log_flash = flash;
    data_log_capacity = flash->chip.capacity / (uint32_t)sizeof(data_log_flash_record_t);
    data_log_count = 0U;
    data_log_next_slot = 0U;
    data_log_next_record_no = 1U;
    data_log_initialized = 1U;

    return data_log_scan();
}

uint32_t data_log_get_count(void)
{
    if (data_log_require_ready() != DATA_LOG_OK) {
        return 0U;
    }

    return data_log_count;
}

uint32_t data_log_get_capacity(void)
{
    if (data_log_require_ready() != DATA_LOG_OK) {
        return 0U;
    }

    return data_log_capacity;
}

data_log_status_t data_log_clear_all(void)
{
    data_log_status_t ready = data_log_require_ready();

    if (ready != DATA_LOG_OK) {
        return ready;
    }

    return data_log_erase_all();
}

data_log_status_t data_log_delete_last(uint32_t count)
{
    uint32_t slot;
    uint32_t deleted = 0U;
    data_log_flash_record_t record;
    uint32_t deleted_magic = DATA_LOG_MAGIC_DELETED;
    data_log_status_t ready = data_log_require_ready();

    if (ready != DATA_LOG_OK) {
        return ready;
    }
    if (count == 0U) {
        return DATA_LOG_OK;
    }
    if (count >= data_log_count) {
        return data_log_clear_all();
    }

    slot = data_log_next_slot;
    while (slot > 0U && deleted < count) {
        slot--;
        if (data_log_read_slot(slot, &record) != DATA_LOG_OK) {
            return DATA_LOG_ERROR;
        }

        if (!data_log_is_valid_record(&record)) {
            continue;
        }

        if (sfud_write(data_log_flash,
                       data_log_slot_addr(slot),
                       sizeof(deleted_magic),
                       (const uint8_t *)&deleted_magic) != SFUD_SUCCESS) {
            return DATA_LOG_ERROR;
        }
        deleted++;
    }

    if (deleted != count) {
        return DATA_LOG_NOT_FOUND;
    }

    data_log_count -= deleted;
    data_log_next_record_no = data_log_count + 1U;

    return DATA_LOG_OK;
}

data_log_status_t data_log_write(int32_t target_torque, int32_t current_torque, data_log_record_t *written_record)
{
    data_log_flash_record_t record;
    uint32_t magic = DATA_LOG_MAGIC_VALID;
    uint32_t addr;
    data_log_status_t ready = data_log_require_ready();

    if (ready != DATA_LOG_OK) {
        return ready;
    }
    if (data_log_next_slot >= data_log_capacity) {
        return DATA_LOG_FULL;
    }

    memset(&record, 0xFF, sizeof(record));
    record.record_no = data_log_next_record_no;
    record.tick = HAL_GetTick();
    record.target_torque = target_torque;
    record.current_torque = current_torque;
    record.version = DATA_LOG_RECORD_VERSION;
    record.crc = data_log_calc_crc(&record);

    addr = data_log_slot_addr(data_log_next_slot);
    if (sfud_write(data_log_flash,
                   addr + offsetof(data_log_flash_record_t, record_no),
                   sizeof(data_log_flash_record_t) - offsetof(data_log_flash_record_t, record_no),
                   (const uint8_t *)&record.record_no) != SFUD_SUCCESS) {
        return DATA_LOG_ERROR;
    }

    if (sfud_write(data_log_flash, addr, sizeof(magic), (const uint8_t *)&magic) != SFUD_SUCCESS) {
        return DATA_LOG_ERROR;
    }

    if (written_record != NULL) {
        written_record->tick = record.tick;
        written_record->target_torque = record.target_torque;
        written_record->current_torque = record.current_torque;
        written_record->record_no = record.record_no;
    }

    data_log_count++;
    data_log_next_slot++;
    data_log_next_record_no++;
    if (data_log_next_record_no == 0U) {
        data_log_next_record_no = 1U;
    }

    return DATA_LOG_OK;
}

data_log_status_t data_log_read(uint32_t index, data_log_record_t *record)
{
    uint32_t slot;
    uint32_t active_index = 0U;
    data_log_status_t ready = data_log_require_ready();

    if (ready != DATA_LOG_OK) {
        return ready;
    }
    if (record == NULL) {
        return DATA_LOG_INVALID_PARAM;
    }
    if (index >= data_log_count) {
        return DATA_LOG_NOT_FOUND;
    }

    for (slot = 0U; slot < data_log_next_slot; slot++) {
        data_log_flash_record_t flash_record;

        if (data_log_read_slot(slot, &flash_record) != DATA_LOG_OK) {
            return DATA_LOG_ERROR;
        }
        if (!data_log_is_valid_record(&flash_record)) {
            continue;
        }

        if (active_index == index) {
            record->tick = flash_record.tick;
            record->target_torque = flash_record.target_torque;
            record->current_torque = flash_record.current_torque;
            record->record_no = flash_record.record_no;
            return DATA_LOG_OK;
        }
        active_index++;
    }

    return DATA_LOG_NOT_FOUND;
}

static const char *data_log_status_text(data_log_status_t status)
{
    switch (status) {
    case DATA_LOG_OK:
        return "ok";
    case DATA_LOG_ERROR:
        return "error";
    case DATA_LOG_FULL:
        return "full";
    case DATA_LOG_NOT_FOUND:
        return "not_found";
    case DATA_LOG_INVALID_PARAM:
        return "invalid_param";
    case DATA_LOG_NOT_READY:
        return "not_ready";
    default:
        return "unknown";
    }
}

void data_log_print_info(void)
{
    data_log_status_t ready = data_log_require_ready();

    printf("data_log status: %s\n", data_log_status_text(ready));
    if (ready != DATA_LOG_OK) {
        return;
    }

    printf("count: %lu\n", (unsigned long)data_log_count);
    printf("capacity: %lu\n", (unsigned long)data_log_capacity);
    printf("next_slot: %lu\n", (unsigned long)data_log_next_slot);
    printf("next_record_no: %lu\n", (unsigned long)data_log_next_record_no);
    if (data_log_flash != NULL) {
        printf("flash_capacity: %lu\n", (unsigned long)data_log_flash->chip.capacity);
        printf("erase_gran: %lu\n", (unsigned long)data_log_flash->chip.erase_gran);
    }
}

void data_log_print_record(uint32_t index)
{
    data_log_record_t record;
    data_log_status_t status = data_log_read(index, &record);

    if (status != DATA_LOG_OK) {
        printf("data_log read[%lu]: %s\n",
               (unsigned long)index,
               data_log_status_text(status));
        return;
    }

    printf("[%lu] no=%lu tick=%lu target=%ld current=%ld\n",
           (unsigned long)index,
           (unsigned long)record.record_no,
           (unsigned long)record.tick,
           (long)record.target_torque,
           (long)record.current_torque);
}

void data_log_print_all(uint32_t max_count)
{
    uint32_t i;
    uint32_t print_count;
    data_log_status_t ready = data_log_require_ready();

    if (ready != DATA_LOG_OK) {
        printf("data_log status: %s\n", data_log_status_text(ready));
        return;
    }

    print_count = data_log_count;
    if (max_count != 0U && print_count > max_count) {
        print_count = max_count;
    }

    printf("data_log records: %lu/%lu\n",
           (unsigned long)print_count,
           (unsigned long)data_log_count);

    for (i = 0U; i < print_count; i++) {
        data_log_print_record(i);
    }
}

data_log_status_t data_log_test_write_2000_5ms(void)
{
    enum {
        TEST_RECORD_COUNT = 2000U,
        TEST_INTERVAL_MS = 5U,
        TEST_TARGET_BASE = 1500,
        TEST_CURRENT_BASE = 1400
    };
    uint32_t i;
    data_log_status_t status;

    printf("data_log test: erase old records\n");
    status = data_log_clear_all();
    if (status != DATA_LOG_OK) {
        printf("data_log test erase failed: %s\n", data_log_status_text(status));
        return status;
    }

    printf("data_log test: write %u records, interval %u ms\n",
           (unsigned int)TEST_RECORD_COUNT,
           (unsigned int)TEST_INTERVAL_MS);

    for (i = 0U; i < TEST_RECORD_COUNT; i++) {
        int32_t target = (int32_t)(TEST_TARGET_BASE + (int32_t)i);
        int32_t current = (int32_t)(TEST_CURRENT_BASE + (int32_t)i);
        data_log_record_t written;

        status = data_log_write(target, current, &written);
        if (status != DATA_LOG_OK) {
            printf("data_log test write[%lu] failed: %s\n",
                   (unsigned long)i,
                   data_log_status_text(status));
            return status;
        }

        if (written.record_no != (i + 1U) ||
            written.target_torque != target ||
            written.current_torque != current) {
            printf("data_log test write[%lu] mismatch\n", (unsigned long)i);
            return DATA_LOG_ERROR;
        }

        if (((i + 1U) % 100U) == 0U) {
            printf("data_log test written: %lu\n", (unsigned long)(i + 1U));
        }

        HAL_Delay(TEST_INTERVAL_MS);
    }

    if (data_log_get_count() != TEST_RECORD_COUNT) {
        printf("data_log test count mismatch: %lu/%u\n",
               (unsigned long)data_log_get_count(),
               (unsigned int)TEST_RECORD_COUNT);
        return DATA_LOG_ERROR;
    }

    printf("data_log test: verify records\n");
    for (i = 0U; i < TEST_RECORD_COUNT; i++) {
        int32_t target = (int32_t)(TEST_TARGET_BASE + (int32_t)i);
        int32_t current = (int32_t)(TEST_CURRENT_BASE + (int32_t)i);
        data_log_flash_record_t record;

        status = data_log_read_slot(i, &record);
        if (status != DATA_LOG_OK) {
            printf("data_log test read slot[%lu] failed: %s\n",
                   (unsigned long)i,
                   data_log_status_text(status));
            return status;
        }

        if (!data_log_is_valid_record(&record) ||
            record.record_no != (i + 1U) ||
            record.target_torque != target ||
            record.current_torque != current) {
            printf("data_log test read[%lu] mismatch: magic=%08lX no=%lu target=%ld current=%ld\n",
                   (unsigned long)i,
                   (unsigned long)record.magic,
                   (unsigned long)record.record_no,
                   (long)record.target_torque,
                   (long)record.current_torque);
            return DATA_LOG_ERROR;
        }

        if (((i + 1U) % 100U) == 0U) {
            printf("data_log test verified: %lu\n", (unsigned long)(i + 1U));
        }
    }

    printf("data_log test ok: %u records\n", (unsigned int)TEST_RECORD_COUNT);
    return DATA_LOG_OK;
}
