#include "main.h"

multi_timer_t timer_key_hold;
//uint16_t torque_value = 2025;
//uint16_t angle_value = 73;
static uint8_t select_state = 0;
clockwise_direction_t g_direction = clockwise;
static uint32_t key_hold_start_time = 0;

ui_label_t torque, angle, clock, unit, angle_mark, model, wifi_status;
ui_shape_t line_upper;
ui_shape_t line_lower;
void timer_key_up_hold_callback(multi_timer_t *timer, void *user_data)
{
    uint32_t current_time = HAL_GetTick();
    uint32_t hold_duration = current_time - key_hold_start_time;
    int step = (hold_duration > KEY_HOLD_FAST_THRESHOLD_MS) ? 100 : 10;

    if (select_state == 1) {
        if (usr_config.Torque_value + step <= gSetNmTorqueMax) {
            usr_config.Torque_value += step;
        }
        else{
            usr_config.Torque_value = gSetNmTorqueMax;
        }
        torque.base.dirty = UI_DIRTY;
    } else if (select_state == 3) {
        if (usr_config.angle_value + 10 <= ANGLE_MAX) {
            usr_config.angle_value += 10;
        }
        angle.base.dirty = UI_DIRTY;
    }
}
void timer_key_down_hold_callback(multi_timer_t *timer, void *user_data)
{
    uint32_t current_time = HAL_GetTick();
    uint32_t hold_duration = current_time - key_hold_start_time;
    int step = (hold_duration > KEY_HOLD_FAST_THRESHOLD_MS) ? 100 : 10;

    if (select_state == 1) {
        if (usr_config.Torque_value > step) {
            usr_config.Torque_value -= step;
            torque.base.dirty = UI_DIRTY;
        }
    } else if (select_state == 3) {
        if (usr_config.angle_value % 10) {
            usr_config.angle_value -=  usr_config.angle_value % 10;
        }
        if (usr_config.angle_value > 10) {
            usr_config.angle_value -= 10;
        }
        angle.base.dirty = UI_DIRTY;
    }
}

void ui_label_event_main(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;

    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl) &&
                           (select_state == 1 || select_state == 3)) ?
                          ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl) &&
                             (select_state == 1 || select_state == 3)) ?
                            ctrl->focus_text_color : ctrl->text_color;

        if (label->font) {
            char buf[16];
            if (ctrl == &torque.base) {
                snprintf(buf, sizeof(buf), "%4d", usr_config.Torque_value);
            } else {
                snprintf(buf, sizeof(buf), "%3d", usr_config.angle_value);
            }
            lcd_draw_text(ui_resolve_font(label->font), buf, ctrl->x, ctrl->y, text_color, bg_color);
        }
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_KEY_UP) {
        if (select_state == 1) {
            if (usr_config.Torque_value + 1 <= gSetNmTorqueMax) {
                usr_config.Torque_value += 1;
            }
            else {
                usr_config.Torque_value = gSetNmTorqueMax;
            }
            ctrl->dirty = UI_DIRTY;
        } else if (select_state == 3) {
            if (usr_config.angle_value + 1 <= ANGLE_MAX) {
                usr_config.angle_value += 1;
                ctrl->dirty = UI_DIRTY;
            }
        }
    } else if (event == UI_EVENT_KEY_DOWN) {
        if (select_state == 1) {
            if (usr_config.Torque_value - 1 >= 0) {
                usr_config.Torque_value -= 1;
                ctrl->dirty = UI_DIRTY;
            }
        } else if (select_state == 3) {
            if (usr_config.angle_value - 1 >= 0) {
                usr_config.angle_value -= 1;
                ctrl->dirty = UI_DIRTY;
            }
        }
    } else if (event == UI_EVENT_CLICK) {
        multi_timer_stop(&timer_key_hold);

        if (get_setting_flags(angle_flag)) {
            select_state = (select_state == 3) ? 0 : (select_state == 1) ? 3 : 1;
        } else {
            select_state = (select_state == 1) ? 0 : 1;
        }

        if (select_state == 1) {
            ui_set_focus_control(&torque.base);
        } else if (select_state == 3) {
            ui_set_focus_control(&angle.base);
        } else {
            // ui_set_focus_control(NULL);
        }

        torque.base.dirty = UI_DIRTY;
        angle.base.dirty = UI_DIRTY;
    } else if (event == UI_EVENT_KEY_CONFIRM_HOLD) {
        select_state = 0;
        ui_switch_screen(UI_SCREEN_MAIN_LIST);
    } else if (event == UI_EVENT_KEY_UP_HOLD) {
        key_hold_start_time = HAL_GetTick();
        if (select_state == 1) {
            if (usr_config.Torque_value % 10) {
                usr_config.Torque_value += 10 - usr_config.Torque_value % 10;
            }
        }
        else if (select_state == 3) {
            if (usr_config.angle_value % 10) {
                usr_config.angle_value += 10 - usr_config.angle_value % 10;
            }
        }
        multi_timer_start_periodic(&timer_key_hold, KEY_HOLD_INTERVAL_TIME_MS, timer_key_up_hold_callback, NULL);
    } else if (event == UI_EVENT_KEY_DOWN_HOLD) {
        key_hold_start_time = HAL_GetTick();
        if (select_state == 1) {
            if (usr_config.Torque_value % 10) {
                usr_config.Torque_value -= usr_config.Torque_value % 10;
            }
        }
        else if (select_state == 3) {
            if (usr_config.angle_value % 10) {
                usr_config.angle_value -= usr_config.angle_value % 10;
            }
        }
        multi_timer_start_periodic(&timer_key_hold, KEY_HOLD_INTERVAL_TIME_MS, timer_key_down_hold_callback, NULL);
    } else if (event == UI_EVENT_KEY_UP_RELEASED || event == UI_EVENT_KEY_DOWN_RELEASED) {
        multi_timer_stop(&timer_key_hold);
    }
}

void ui_label_event_direction(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;
    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ?
                            ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl)) ?
                            ctrl->focus_text_color : ctrl->text_color;

        lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);

        set_clock_direction(g_direction);
        if (label->font && label->text) {
            lcd_draw_text(ui_resolve_font(label->font), label->text, ctrl->x, ctrl->y,
                            text_color, bg_color);
        }
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;
    }
}

void main_screen_on_enter(void* param)
{
    if (get_unit_selected() == nm) {
        ui_set_pos(&unit.base, 130, 50);
        ui_label_set_text(&unit, "Nm");
    } else if (get_unit_selected() == ft_lbs) {
        usr_config.Torque_value = nm_to_lbs_ft(usr_config.Torque_value);
        ui_set_pos(&unit.base,100, 50);
        ui_label_set_text(&unit, "ft/lbs");
    }
}
//usr_config.angle_value  usr_config.Torque_value
void ui_main_screen_init(void)
{
        // creat line
    ui_line_create(UI_SCREEN_MAIN, &line_upper, 0, 25, 160, 25, COLOR_WHITE);
    ui_line_create(UI_SCREEN_MAIN, &line_lower, 0, 75, 160, 75, COLOR_WHITE);

    ui_label_create(UI_SCREEN_MAIN, &clock, 2, 1, 160, 24,
                "Clockwise", &songti_regular_20_font, ui_label_event_direction);
    ui_set_text_color(&clock.base, COLOR_BRRED);
    // ui_set_focus_color(&clock.base, COLOR_MAGENTA);
    set_clock_direction(clockwise);

    ui_label_create(UI_SCREEN_MAIN, &wifi_status, 160 - 50, 1, 30, 20,
                " ", &songti_regular_20_font, ui_label_event);
    ui_set_text_color(&wifi_status.base, COLOR_YELLOW);

    ui_label_create(UI_SCREEN_MAIN, &model, 160 - 30, 1, 30, 20,
                MODEL_TEXT, &songti_regular_20_font, ui_label_event);

    ui_label_create(UI_SCREEN_MAIN, &unit, 130, 50, 60, 24,
                "Nm", &songti_regular_20_font, ui_label_event);

    ui_label_create(UI_SCREEN_MAIN, &torque, 2, 27, 100, 30,
                   "", &inconsolata_bold_45_font, ui_label_event_main);
    ui_set_focus_color(&torque.base, COLOR_YELLOW);

    ui_label_create(UI_SCREEN_MAIN, &angle, 2, 77, 80, 30,
                   "", &inconsolata_bold_45_font, ui_label_event_main);
    ui_set_focus_color(&angle.base, COLOR_YELLOW);

    ui_label_create(UI_SCREEN_MAIN, &angle_mark, 83, 78, 10, 10,
                   "o", &songti_regular_20_font, ui_label_event);

    ui_screen_set_events(UI_SCREEN_MAIN, main_screen_on_enter, NULL);

    ui_set_focus_control(&torque.base);
}

void set_torque_value(int value)
{
//    torque_value = value;
    usr_config.Torque_value = value;
    torque.base.dirty = UI_DIRTY;
}

void set_angle_value(int value)
{
    usr_config.angle_value = value;
    angle.base.dirty = UI_DIRTY;
}

void set_clock_direction(clockwise_direction_t direction)
{
    if (direction) {
        if (ui_current_language() == LANG_CHINESE) {
            ui_label_set_text(&clock, "\xe9\xa1\xba\xe6\x97\xb6\xe9\x92\x88");
        } else if (ui_current_language() == LANG_RUSSIAN) {
            ui_label_set_text(&clock, "\xd0\x9f\xd0\xbe\x20\xd1\x87\xd0\xb0\xd1\x81\xd0\xbe\xd0\xb2\xd0\xbe\xd0\xb9");
        } else {
            ui_label_set_text(&clock, "Clockwise");
        }
    } else {
        if (ui_current_language() == LANG_CHINESE) {
            ui_label_set_text(&clock, "\xe9\x80\x86\xe6\x97\xb6\xe9\x92\x88");
        } else if (ui_current_language() == LANG_RUSSIAN) {
            ui_label_set_text(&clock, "\xd0\x9f\xd1\x80\xd0\xbe\xd1\x82\xd0\xb8\xd0\xb2\x20\xd1\x87\xd0\xb0\xd1\x81\x2e");
        } else {
            ui_label_set_text(&clock, "AntiClockwise");
        }
    }
}

void set_wifi_status_client_connected(void)
{
    ui_label_set_text(&wifi_status, "C");
}

void set_wifi_status_client_disconnected(void)
{
    ui_label_set_text(&wifi_status, " ");
}

