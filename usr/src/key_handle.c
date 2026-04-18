#include "main.h"

static key_t keys[KEY_NUM];

static key_callback_t key_callbacks[KEY_NUM][KEY_EVENT_COMBO + 1];

static key_id_t combo_keys[KEY_COMBO_MAX];
static uint8_t combo_num = 0;

static bool key_hw_read(uint8_t pin);

void key_handle_init(void)
{
    for (int i = 0; i < KEY_NUM; ++i) {
        keys[i].pin = i;
        keys[i].active_level = KEY_ACTIVE_LOW;
        keys[i].pressed = false;
        keys[i].press_time = 0;
        keys[i].long_reported = false;
        keys[i].hold_reported = false;
        keys[i].click_count = 0;
        keys[i].click_timer = 0;
        keys[i].click_pending = false;
        for (int j = 0; j <= (int)KEY_EVENT_COMBO; ++j) {
            key_callbacks[i][j] = NULL;
        }
    }
    combo_num = 0;
}

void key_handle_set_callback(key_id_t key_id, key_event_t event, key_callback_t cb)
{
    if (key_id < KEY_NUM && event > KEY_EVENT_NONE && event <= KEY_EVENT_COMBO) {
        key_callbacks[key_id][event] = cb;
    }
}

void key_handle_set_combo(key_id_t *key_ids, uint8_t num)
{
    if (num > KEY_COMBO_MAX) num = KEY_COMBO_MAX;
    for (int i = 0; i < num; ++i) {
        combo_keys[i] = key_ids[i];
    }
    combo_num = num;
}

void key_handle_set_active_level(key_id_t key_id, key_active_level_t level)
{
    if (key_id < KEY_NUM) {
        keys[key_id].active_level = level;
    }
}


static bool key_is_effective(key_id_t key_id)
{
    bool pin_state = key_hw_read(keys[key_id].pin);
    if (keys[key_id].active_level == KEY_ACTIVE_HIGH)
        return pin_state;
    else
        return !pin_state;
}

void key_handle_scan(void)
{
    for (int i = 0; i < KEY_NUM; ++i) {
        bool now_pressed = key_is_effective((key_id_t)i);
        if (now_pressed) {
            if (!keys[i].pressed) {
                keys[i].pressed = true;
                keys[i].press_time = 0;
                keys[i].long_reported = false;
                keys[i].hold_reported = false;
                if (key_callbacks[i][KEY_EVENT_PRESSED])
                    key_callbacks[i][KEY_EVENT_PRESSED]((key_id_t)i, KEY_EVENT_PRESSED);
            } else {
                keys[i].press_time++;
                if (keys[i].press_time >= KEY_HOLD_TIME && !keys[i].hold_reported) {
                    keys[i].hold_reported = true;
                    if (key_callbacks[i][KEY_EVENT_HOLD])
                        key_callbacks[i][KEY_EVENT_HOLD]((key_id_t)i, KEY_EVENT_HOLD);
                }
                if (keys[i].press_time >= KEY_LONG_PRESS_TIME && !keys[i].long_reported) {
                    keys[i].long_reported = true;
                    if (key_callbacks[i][KEY_EVENT_LONG])
                        key_callbacks[i][KEY_EVENT_LONG]((key_id_t)i, KEY_EVENT_LONG);
                }
            }
        } else {
            if (keys[i].pressed) {
                if (key_callbacks[i][KEY_EVENT_RELEASED]) {
                    key_callbacks[i][KEY_EVENT_RELEASED]((key_id_t)i, KEY_EVENT_RELEASED);
                }
                if (keys[i].press_time >= KEY_SHORT_PRESS_TIME && keys[i].press_time < KEY_LONG_PRESS_TIME) {
                    if (key_callbacks[i][KEY_EVENT_SHORT]) {
                        key_callbacks[i][KEY_EVENT_SHORT]((key_id_t)i, KEY_EVENT_SHORT);
                    }
                    keys[i].click_count++;
                    keys[i].click_timer = 0;
                    keys[i].click_pending = true;
                }
                keys[i].pressed = false;
                keys[i].press_time = 0;
                keys[i].long_reported = false;
                keys[i].hold_reported = false;
            }

            if (keys[i].click_pending) {
                keys[i].click_timer++;

                if (keys[i].click_timer > KEY_CLICK_INTERVAL) {
                    if (keys[i].click_count == 1 && key_callbacks[i][KEY_EVENT_SHORT])
                        key_callbacks[i][KEY_EVENT_SHORT]((key_id_t)i, KEY_EVENT_SHORT);
                    else if (keys[i].click_count == 2 && key_callbacks[i][KEY_EVENT_DOUBLE])
                        key_callbacks[i][KEY_EVENT_DOUBLE]((key_id_t)i, KEY_EVENT_DOUBLE);
                    else if (keys[i].click_count >= 3 && key_callbacks[i][KEY_EVENT_TRIPLE])
                        key_callbacks[i][KEY_EVENT_TRIPLE]((key_id_t)i, KEY_EVENT_TRIPLE);

                    keys[i].click_count = 0;
                    keys[i].click_timer = 0;
                    keys[i].click_pending = false;
                }
            }
        }
    }

    // Combo check
    if (combo_num > 1) {
        bool all_pressed = true;
        for (int i = 0; i < combo_num; ++i) {
            if (!key_is_effective(combo_keys[i])) {
                all_pressed = false;
                break;
            }
        }
        static bool combo_reported = false;
        if (all_pressed && !combo_reported) {
            combo_reported = true;
            for (int i = 0; i < combo_num; ++i) {
                if (key_callbacks[combo_keys[i]][KEY_EVENT_COMBO])
                    key_callbacks[combo_keys[i]][KEY_EVENT_COMBO](combo_keys[i], KEY_EVENT_COMBO);
            }
        }
        if (!all_pressed) {
            combo_reported = false;
        }
    }
}
// User should implement this function according to hardware
static bool key_hw_read(uint8_t pin)
{
    // Example: return HAL_GPIO_ReadPin(KEYx_GPIO_Port, KEYx_Pin);
    bool key_state = false;

    switch (pin)
    {
    case KEY_PLUS:
        key_state = HAL_GPIO_ReadPin(KEY_CONFIRM_GPIO_Port, KEY_CONFIRM_Pin);
        break;
    case KEY_MINUS:
        key_state = HAL_GPIO_ReadPin(KEY_DOWN_GPIO_Port, KEY_DOWN_Pin);
        break;
    case KEY_CONFIRM:
        key_state = HAL_GPIO_ReadPin(KEY_UP_GPIO_Port, KEY_UP_Pin);
        break;
    default:
        break;
    }
    return key_state;
}



void key_init()
{
    key_handle_init();
    key_handle_set_active_level(KEY_PLUS, KEY_ACTIVE_LOW);
    key_handle_set_active_level(KEY_MINUS, KEY_ACTIVE_LOW);
    key_handle_set_active_level(KEY_CONFIRM, KEY_ACTIVE_LOW);
}
