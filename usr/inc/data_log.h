#ifndef DATA_LOG_H
#define DATA_LOG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum {
    DATA_LOG_OK = 0,
    DATA_LOG_ERROR,
    DATA_LOG_FULL,
    DATA_LOG_NOT_FOUND,
    DATA_LOG_INVALID_PARAM,
    DATA_LOG_NOT_READY
} data_log_status_t;

typedef struct {
    uint32_t tick;
    int32_t target_torque;
    int32_t current_torque;
    uint32_t record_no;
} data_log_record_t;

/* Call after sfud_init(). */
data_log_status_t data_log_init(void);
uint32_t data_log_get_count(void);
uint32_t data_log_get_capacity(void);
data_log_status_t data_log_clear_all(void);
/* Marks the newest records deleted. Space is reclaimed only by data_log_clear_all(). */
data_log_status_t data_log_delete_last(uint32_t count);
data_log_status_t data_log_write(int32_t target_torque, int32_t current_torque, data_log_record_t *written_record);
data_log_status_t data_log_read(uint32_t index, data_log_record_t *record);

void data_log_print_info(void);
void data_log_print_record(uint32_t index);
void data_log_print_all(uint32_t max_count);
data_log_status_t data_log_test_write_2000_5ms(void);

#ifdef __cplusplus
}
#endif

#endif
