#include "main.h"


extern multi_timer_t timer_key_hold; 
static int act_torque_value;
static int expect_torque_value;
static uint8_t select_state = 0;
static uint32_t key_hold_start_time = 0;
uint8_t g_current_point_index = 0;
char title_act_buf[64] = "Actual Torque";
unit_t g_last_unit_point_cali;

ui_label_t act_torque, expect_torque, title_point_cali, title_act_torque, unit_cali, unit_cali1;
ui_shape_t line_upper_cali;
ui_shape_t line_lower_cali;

void timer_key_up_hold_callback_cali(multi_timer_t *timer, void *user_data)
{
    uint32_t current_time = HAL_GetTick();
    uint32_t hold_duration = current_time - key_hold_start_time;
    int step = (hold_duration > KEY_HOLD_FAST_THRESHOLD_MS) ? 100 : 10;
    
    if (select_state >= 1) {
        if (act_torque_value + step <= gSetNmTorqueMax) {
            act_torque_value += step;
        } else {
            act_torque_value = gSetNmTorqueMax;
        }
        if (act_torque_value < gSetNmTorqueMin) {
            act_torque_value = gSetNmTorqueMin;
        }
        act_torque.base.dirty = UI_DIRTY;
    } else {
        if (expect_torque_value + step <= gSetNmTorqueMax) {
            expect_torque_value += step;
        } else {
            expect_torque_value = gSetNmTorqueMax;
        }
        if (expect_torque_value < gSetNmTorqueMin) {
            expect_torque_value = gSetNmTorqueMin;
        }
        expect_torque.base.dirty = UI_DIRTY;
    }
}
void timer_key_down_hold_callback_cali(multi_timer_t *timer, void *user_data)
{
    uint32_t current_time = HAL_GetTick();
    uint32_t hold_duration = current_time - key_hold_start_time;
    int step = (hold_duration > KEY_HOLD_FAST_THRESHOLD_MS) ? 100 : 10;
    
    if (select_state >= 1) {
        if (act_torque_value - step >= gSetNmTorqueMin) {
            act_torque_value -= step;
        } else {
            act_torque_value = gSetNmTorqueMin;
        }
        act_torque.base.dirty = UI_DIRTY;
    } else {
        if (expect_torque_value - step >= gSetNmTorqueMin) {
            expect_torque_value -= step;
        } else {
            expect_torque_value = gSetNmTorqueMin;
        }
        expect_torque.base.dirty = UI_DIRTY;
    }
}

void ui_label_event_cali(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;
    
    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_text_color : ctrl->text_color;

        if (label->font) {
            char buf[16];
            if (ctrl == &act_torque.base) {
                snprintf(buf, sizeof(buf), "%4d", act_torque_value);
            } else {
                snprintf(buf, sizeof(buf), "%4d", expect_torque_value);
            }
            lcd_draw_text(ui_resolve_font(label->font), buf, ctrl->x, ctrl->y, text_color, bg_color);
        }
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_KEY_UP) {
        if (select_state > 0) {
            if (act_torque_value + 1 <= gSetNmTorqueMax) {
                act_torque_value += 1;
                ctrl->dirty = UI_DIRTY;
            } else {
                act_torque_value = gSetNmTorqueMax;
                ctrl->dirty = UI_DIRTY;
            }
        } else {
            if (expect_torque_value + 1 <= gSetNmTorqueMax) {
                expect_torque_value += 1;
                ctrl->dirty = UI_DIRTY;
            } else {
                expect_torque_value = gSetNmTorqueMax;
                ctrl->dirty = UI_DIRTY;
            }
        }
    } else if (event == UI_EVENT_KEY_DOWN) {
        if (select_state > 0) {
            if (act_torque_value - 1 >= gSetNmTorqueMin) {
                act_torque_value -= 1;
                ctrl->dirty = UI_DIRTY;
            } else {
                act_torque_value = gSetNmTorqueMin;
                ctrl->dirty = UI_DIRTY;
            }
        } else {
            if (expect_torque_value - 1 >= gSetNmTorqueMin) {
                expect_torque_value -= 1;
                ctrl->dirty = UI_DIRTY;
            } else {
                expect_torque_value = gSetNmTorqueMin;
                ctrl->dirty = UI_DIRTY;
            }
        }
    } else if (event == UI_EVENT_CLICK) {
        
        if (select_state == 0) {
            ui_set_focus_control(&act_torque.base);
        }
        
        if (select_state >= 1) {
            if (get_unit_selected() == ft_lbs) {
                act_torque_value = lbs_ft_to_nm(act_torque_value);
                expect_torque_value = lbs_ft_to_nm(expect_torque_value);
            }
            usr_point_cali.point_cali[g_current_point_index].expect_torque = expect_torque_value;
            usr_point_cali.point_cali[g_current_point_index].act_torque[select_state - 1] = act_torque_value;
            
            act_torque_value = usr_point_cali.point_cali[g_current_point_index].act_torque[select_state];
            if (get_unit_selected() == ft_lbs) {
                act_torque_value = lbs_ft_to_nm(act_torque_value);
            }
        }
        if (select_state >= 5) {
            select_state = 0;
            if (ui_current_language() == LANG_CHINESE) {
                snprintf(title_act_buf, sizeof(title_act_buf), "\xe5\xae\x9e\xe9\x99\x85\xe6\x89\xad\xe7\x9f\xa9 %d", 1);
            } else if (ui_current_language() == LANG_RUSSIAN) {
                snprintf(title_act_buf, sizeof(title_act_buf), "\xd0\xa4\xd0\xb0\xd0\xba\xd1\x82\x2e\x20\xd0\xbc\xd0\xbe\xd0\xbc\xd0\xb5\xd0\xbd\xd1\x82" " %d", 1);
            } else {
                snprintf(title_act_buf, sizeof(title_act_buf), "Actual Torque %d", 1);
            }
            ui_label_set_text(&title_act_torque, title_act_buf);
            ui_switch_screen(UI_SCREEN_POINT_CALI_LIST);
        } else {
            select_state++;
            if (ui_current_language() == LANG_CHINESE) {
                snprintf(title_act_buf, sizeof(title_act_buf), "\xe5\xae\x9e\xe9\x99\x85\xe6\x89\xad\xe7\x9f\xa9 %d", select_state);
            } else if (ui_current_language() == LANG_RUSSIAN) {
                snprintf(title_act_buf, sizeof(title_act_buf), "\xd0\xa4\xd0\xb0\xd0\xba\xd1\x82\x2e\x20\xd0\xbc\xd0\xbe\xd0\xbc\xd0\xb5\xd0\xbd\xd1\x82" " %d", select_state);
            } else {
                snprintf(title_act_buf, sizeof(title_act_buf), "Actual Torque %d", select_state);
            }
            ui_label_set_text(&title_act_torque, title_act_buf);
            title_act_torque.base.dirty = UI_DIRTY;
            act_torque.base.dirty = UI_DIRTY;
            expect_torque.base.dirty = UI_DIRTY;
        }
        
    } else if (event == UI_EVENT_KEY_CONFIRM_HOLD) {

    } else if (event == UI_EVENT_KEY_UP_HOLD) {
        key_hold_start_time = HAL_GetTick();
        if (select_state >= 1) {
            if (act_torque_value % 10) {
                act_torque_value += 10 - act_torque_value % 10;
            }
        } else {
            if (expect_torque_value % 10) {
                expect_torque_value += 10 - expect_torque_value % 10;
            }
        }
        multi_timer_start_periodic(&timer_key_hold, KEY_HOLD_INTERVAL_TIME_MS, timer_key_up_hold_callback_cali, NULL);
    } else if (event == UI_EVENT_KEY_DOWN_HOLD) {
        key_hold_start_time = HAL_GetTick();
        if (select_state >= 1) {
            if (act_torque_value % 10) {
                act_torque_value -= act_torque_value % 10;
            }
        } else {
            if (expect_torque_value % 10) {
                expect_torque_value -= expect_torque_value % 10;
            }
        }
        multi_timer_start_periodic(&timer_key_hold, KEY_HOLD_INTERVAL_TIME_MS, timer_key_down_hold_callback_cali, NULL);
    } else if (event == UI_EVENT_KEY_UP_RELEASED || event == UI_EVENT_KEY_DOWN_RELEASED) {
        multi_timer_stop(&timer_key_hold);
    }
}

void ui_point_cali_screen_on_enter(void* param)
{
    if (ui_current_language() == LANG_CHINESE) {
        ui_label_set_text(&title_act_torque, "\xe5\xae\x9e\xe9\x99\x85\xe6\x89\xad\xe7\x9f\xa9 1");
    } else if (ui_current_language() == LANG_RUSSIAN) {
        ui_label_set_text(&title_act_torque, "\xd0\xa4\xd0\xb0\xd0\xba\xd1\x82\x2e\x20\xd0\xbc\xd0\xbe\xd0\xbc\xd0\xb5\xd0\xbd\xd1\x82" " 1");
    } else {
        ui_label_set_text(&title_act_torque, "Actual Torque 1");
    }

    act_torque_value = usr_point_cali.point_cali[g_current_point_index].act_torque[0];
    expect_torque_value = usr_point_cali.point_cali[g_current_point_index].expect_torque;

    if (get_unit_selected() == nm) {
        ui_set_pos(&unit_cali.base, 134, 65);
        ui_label_set_text(&unit_cali, "Nm");
        ui_set_pos(&unit_cali1.base, 134, 104);
        ui_label_set_text(&unit_cali1, "Nm");
    } else if (get_unit_selected() == ft_lbs) {
        act_torque_value = nm_to_lbs_ft(act_torque_value);
        expect_torque_value = nm_to_lbs_ft(expect_torque_value);
        ui_set_pos(&unit_cali.base, 100, 65);
        ui_label_set_text(&unit_cali, "ft/lbs");
        ui_set_pos(&unit_cali1.base, 100, 104);
        ui_label_set_text(&unit_cali1, "ft/lbs");
    }
}

void ui_point_cali_screen_init(void)
{
    ui_screen_set_events(UI_SCREEN_POINT_CALI, ui_point_cali_screen_on_enter, NULL);
    ui_label_create(UI_SCREEN_POINT_CALI, &title_point_cali, 4, 1 + 2, 50, 24, 
    "Point Calibr.", &songti_regular_20_font, ui_label_event);
        
    // creat line
    ui_line_create(UI_SCREEN_POINT_CALI, &line_upper_cali, 0, 27 + 2, 160, 27 + 2, COLOR_WHITE);
    ui_line_create(UI_SCREEN_POINT_CALI, &line_lower_cali, 0, 88 + 2, 160, 88 + 2, COLOR_WHITE);
        
    ui_label_create(UI_SCREEN_POINT_CALI, &title_act_torque, 4, 32 + 2, 160, 20, 
        "Actual Torque 1", &songti_regular_20_font, ui_label_event);
    if (ui_current_language() == LANG_CHINESE) {
        ui_label_set_text(&title_act_torque, "\xe5\xae\x9e\xe9\x99\x85\xe6\x89\xad\xe7\x9f\xa9 1");
    } else if (ui_current_language() == LANG_RUSSIAN) {
        ui_label_set_text(&title_act_torque, "\xd0\xa4\xd0\xb0\xd0\xba\xd1\x82\x2e\x20\xd0\xbc\xd0\xbe\xd0\xbc\xd0\xb5\xd0\xbd\xd1\x82" " 1");
    }
            
    ui_label_create(UI_SCREEN_POINT_CALI, &act_torque, 24, 54 + 2, 100, 20, 
                    "", &inconsolata_bold_30_font, ui_label_event_cali);
    ui_set_focus_color(&act_torque.base, COLOR_YELLOW);
                
    ui_label_create(UI_SCREEN_POINT_CALI, &unit_cali, 134, 63 + 2, 80, 20, 
                "Nm", &songti_regular_20_font, ui_label_event);

    ui_label_create(UI_SCREEN_POINT_CALI, &expect_torque, 24, 93 + 2, 20, 20, 
                    "", &inconsolata_bold_30_font, ui_label_event_cali);
    ui_set_focus_color(&expect_torque.base, COLOR_YELLOW);
    
        
    ui_label_create(UI_SCREEN_POINT_CALI, &unit_cali1, 134, 102 + 2, 20, 20, 
                "Nm", &songti_regular_20_font, ui_label_event);

    ui_set_screen_focus_control(UI_SCREEN_POINT_CALI, &expect_torque.base);
}

void set_act_torque_value(int value)
{
    act_torque_value = value;
    act_torque.base.dirty = UI_DIRTY;
}

void set_expect_torque_value(int value)
{
    expect_torque_value = value;
    expect_torque.base.dirty = UI_DIRTY;
}
