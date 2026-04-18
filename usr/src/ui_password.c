#include "main.h"


static uint8_t password_digits[6] = {1,1,1,1,1,1};
static uint8_t current_digit = 0;
const uint8_t correct_password[6] = {1,1,1,1,1,2};
const uint8_t factory_cali_password[6] = {1,1,1,1,2,2};
static ui_label_t pwd_labels[6], password_title;

extern language_text_t main_list_items[];

void ui_pwd_event(ui_control_t *ctrl, ui_event_t event)
{
    int current_index = -1;
    for (int i = 0; i < 6; i++) {
        if (ctrl == &pwd_labels[i].base) {
            current_index = i;
            break;
        }
    }
    if (current_index == -1) return;

    if (event == UI_EVENT_KEY_UP || event == UI_EVENT_KEY_DOWN) {
        if (current_index == current_digit) {
            if (event == UI_EVENT_KEY_UP) {
                password_digits[current_digit] = (password_digits[current_digit] + 1) % 10;
            } else {
                password_digits[current_digit] = (password_digits[current_digit] + 9) % 10;
            }
            ctrl->dirty = UI_DIRTY;
        }
    }
    else if (event == UI_EVENT_DRAW) {
        ui_label_t *label = (ui_label_t *)ctrl;
        char display_char[2] = {0};
        
        if (current_index == current_digit) {
            display_char[0] = '0' + password_digits[current_index];
            lcd_draw_text(label->font, display_char, ctrl->x, ctrl->y, 
                         COLOR_BLACK, COLOR_YELLOW);
        } else {
            display_char[0] = '*';
            lcd_draw_text(label->font, display_char, ctrl->x, ctrl->y, 
                    COLOR_WHITE, COLOR_BLACK);
        }
        // lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);
    }
    else if (event == UI_EVENT_CLICK) {
        if (current_digit == 0) {
            ui_set_focus_control(&pwd_labels[current_digit].base);
        }
        if (current_index == current_digit) {
            if (current_digit < 5) {
                current_digit++;
                ui_set_focus_control(&pwd_labels[current_digit].base);
            } else {
                current_digit = 0;
                ui_set_focus_control(&pwd_labels[current_digit].base);

                ui_screen_id_t screen_id = (ui_screen_id_t)ui_get_screen_param(UI_SCREEN_PASSWORD);
                if (screen_id == UI_SCREEN_FACTORY_CALI) {
                    if (memcmp(password_digits, factory_cali_password, 6) == 0) {
                        ui_switch_screen(UI_SCREEN_FACTORY_CALI);
                    } else {
                        ui_switch_screen(UI_SCREEN_SETTING_LIST);
                    }
                } else if (screen_id == UI_SCREEN_MAIN_LIST) {
                    if (memcmp(password_digits, correct_password, 6) == 0) {
                            main_list_items[4].en =  "Extended";
                            main_list_items[4].cn =  "\xe6\x89\xa9\xe5\xb1\x95";
                    } else {
                        main_list_items[4].en =  "Password";
                        main_list_items[4].cn =  "\xe5\xaf\x86\xe7\xa0\x81";
                    }
                    ui_switch_screen(UI_SCREEN_MAIN_LIST);
                }
                memset(password_digits, 1, sizeof(password_digits));
            }

            for (int i = 0; i < 6; i++) {
                pwd_labels[i].base.dirty = UI_DIRTY;
            }
        }
    }
}

void password_screen_enter(void* param)
{
    // ui_screen_id_t screen_id = (ui_screen_id_t)param;
    if (ui_current_language() == LANG_CHINESE) {
        ui_label_set_text(&password_title, "\xe5\xaf\x86\xe7\xa0\x81:");
    } else {
        ui_label_set_text(&password_title, "Password:");
    }
}

void ui_password_screen_init(void)
{
    for (int i = 0; i < 6; i++) {
        ui_label_create(UI_SCREEN_PASSWORD, &pwd_labels[i], 20 + i * 20, 54, 10, 20, 
            "*", &songti_regular_20_font, ui_pwd_event);
        ui_set_focus_color(&pwd_labels[i].base, COLOR_RED);
    }

    ui_set_focus_control(&pwd_labels[0].base);
    ui_label_create(UI_SCREEN_PASSWORD, &password_title, 6, 1, 80, 24,
                "Password:", &songti_regular_20_font, ui_label_event);
    ui_screen_set_events(UI_SCREEN_PASSWORD, password_screen_enter, NULL);
}
