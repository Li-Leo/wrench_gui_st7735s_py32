#ifndef KEY_HANDLE_H
#define KEY_HANDLE_H

#include <stdint.h>
#include <stdbool.h>

#define KEY_SCAN_TIME_MS            10

#define KEY_SHORT_PRESS_TIME_MS     40
#define KEY_LONG_PRESS_TIME_MS      1000
#define KEY_HOLD_TIME_MS            500
#define KEY_CLICK_INTERVAL_MS       100

#define KEY_SHORT_PRESS_TIME   (KEY_SHORT_PRESS_TIME_MS / KEY_SCAN_TIME_MS)
#define KEY_LONG_PRESS_TIME    (KEY_LONG_PRESS_TIME_MS / KEY_SCAN_TIME_MS)
#define KEY_HOLD_TIME          (KEY_HOLD_TIME_MS / KEY_SCAN_TIME_MS)
#define KEY_CLICK_INTERVAL     (KEY_CLICK_INTERVAL_MS / KEY_SCAN_TIME_MS)

#define KEY_NUM         3
#define KEY_COMBO_MAX   2

typedef enum {
    KEY_PLUS = 0,
    KEY_MINUS,
    KEY_CONFIRM,
    KEY_COUNT
} key_id_t;

typedef enum {
    KEY_EVENT_NONE = 0,
    KEY_EVENT_PRESSED,
    KEY_EVENT_RELEASED,
    KEY_EVENT_HOLD,
    KEY_EVENT_SHORT,
    KEY_EVENT_LONG,
    KEY_EVENT_DOUBLE,
    KEY_EVENT_TRIPLE,
    KEY_EVENT_COMBO,

    KEY_EVENT_COUNT
} key_event_t;

typedef enum {
    KEY_ACTIVE_LOW = 0,
    KEY_ACTIVE_HIGH
} key_active_level_t;

typedef void (*key_callback_t)(key_id_t key_id, key_event_t event);

typedef struct {
    uint8_t             pin;
    key_active_level_t  active_level;
    bool                pressed;
    uint16_t            press_time;
    bool                long_reported;
    bool                hold_reported;
    uint8_t             click_count;
    uint16_t            click_timer;
    bool                click_pending;
} key_t;

void key_handle_init(void);
void key_handle_set_callback(key_id_t key_id, key_event_t event, key_callback_t cb);
void key_handle_scan(void); // call this in a timer (e.g. every 10ms)
void key_handle_set_combo(key_id_t *key_ids, uint8_t num);
void key_handle_set_active_level(key_id_t key_id, key_active_level_t level);
void key_init(void);

#endif /* KEY_HANDLE_H */
