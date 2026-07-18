#include "main.h"


static uint8_t password_digits[8] = {1,1,1,1,1,1,1,1};
static uint8_t current_digit = 0;
static uint8_t active_password_digits = 6;
const uint8_t correct_password[6] = {1,1,1,1,1,2};
const uint8_t factory_cali_password[6] = {1,1,1,1,2,2};
static ui_label_t pwd_labels[8], password_title;

#define PASSWORD_DIGIT_WIDTH       10U
#define PASSWORD_DIGIT_SPACING     18U
#define PASSWORD_DIGIT_Y           54U

extern language_text_t main_list_items[];

void ui_pwd_event(ui_control_t *ctrl, ui_event_t event)
{
    int current_index = -1;
    for (int i = 0; i < active_password_digits; i++) {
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
            lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, COLOR_YELLOW);
            lcd_draw_text(label->font, display_char, ctrl->x, ctrl->y,
                          COLOR_BLACK, COLOR_YELLOW);
        } else {
            display_char[0] = '*';
            lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, COLOR_BLACK);
            lcd_draw_text(label->font, display_char, ctrl->x, ctrl->y,
                          COLOR_WHITE, COLOR_BLACK);
        }
    }
    else if (event == UI_EVENT_CLICK) {
        if (current_digit == 0) {
            ui_set_focus_control(&pwd_labels[current_digit].base);
        }
        if (current_index == current_digit) {
            if (current_digit < active_password_digits - 1U) {
                current_digit++;
                ui_set_focus_control(&pwd_labels[current_digit].base);
            } else {
                ui_screen_id_t screen_id = (ui_screen_id_t)ui_get_screen_param(UI_SCREEN_PASSWORD);

                current_digit = 0;
                ui_set_focus_control(&pwd_labels[current_digit].base);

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
                            main_list_items[4].ru =  "\xd0\xa0\xd0\xb0\xd1\x81\xd1\x88\xd0\xb8\xd1\x80\x2e";
                    } else {
                        main_list_items[4].en =  "Password";
                        main_list_items[4].cn =  "\xe5\xaf\x86\xe7\xa0\x81";
                        main_list_items[4].ru =  "\xd0\x9f\xd0\xb0\xd1\x80\xd0\xbe\xd0\xbb\xd1\x8c";
                    }
                    ui_switch_screen(UI_SCREEN_MAIN_LIST);
                } else if (screen_id == UI_SCREEN_WIFI_AP) {
                    char password[9];

                    for (uint8_t i = 0; i < 8; i++) {
                        password[i] = (char)('0' + password_digits[i]);
                    }
                    password[8] = '\0';
                    ui_wifi_connect_selected_ap_password(password);
                    ui_switch_screen(UI_SCREEN_SETTING_LIST);
                }
                memset(password_digits, 1, sizeof(password_digits));
            }

            for (int i = 0; i < active_password_digits; i++) {
                pwd_labels[i].base.dirty = UI_DIRTY;
            }
        }
    }
    else if (event == UI_EVENT_KEY_CONFIRM_HOLD) {
        ui_screen_id_t screen_id = (ui_screen_id_t)ui_get_screen_param(UI_SCREEN_PASSWORD);

        current_digit = 0;
        memset(password_digits, 1, sizeof(password_digits));
        ui_set_focus_control(&pwd_labels[0].base);

        if (screen_id == UI_SCREEN_WIFI_AP) {
            ui_switch_screen(UI_SCREEN_WIFI_AP);
        } else if (screen_id == UI_SCREEN_MAIN_LIST) {
            ui_switch_screen(UI_SCREEN_MAIN_LIST);
        } else {
            ui_switch_screen(UI_SCREEN_SETTING_LIST);
        }
    }
}

void password_screen_enter(void* param)
{
    ui_screen_id_t screen_id = (ui_screen_id_t)param;
    uint16_t total_width;
    uint16_t start_x;

    current_digit = 0;
    active_password_digits = (screen_id == UI_SCREEN_WIFI_AP) ? 8U : 6U;
    total_width = (uint16_t)(PASSWORD_DIGIT_WIDTH +
                  ((active_password_digits - 1U) * PASSWORD_DIGIT_SPACING));
    start_x = (uint16_t)((LCD_WIDTH - total_width) / 2U);

    for (uint8_t i = 0; i < 8; i++) {
        ui_set_pos(&pwd_labels[i].base,
                   (uint16_t)(start_x + (i * PASSWORD_DIGIT_SPACING)),
                   PASSWORD_DIGIT_Y);
        if (i < active_password_digits) {
            ui_control_show(&pwd_labels[i].base);
            pwd_labels[i].base.dirty = UI_DIRTY;
        } else {
            ui_control_hide(&pwd_labels[i].base);
        }
    }
    ui_set_focus_control(&pwd_labels[0].base);

    if (screen_id == UI_SCREEN_WIFI_AP) {
        if (ui_current_language() == LANG_RUSSIAN) {
            ui_label_set_text(&password_title, "\xd0\x9f\xd0\xb0\xd1\x80\xd0\xbe\xd0\xbb\xd1\x8c\x20\x41\x50\x3a");
        } else {
            ui_label_set_text(&password_title, "AP Password:");
        }
    } else if (ui_current_language() == LANG_CHINESE) {
        ui_label_set_text(&password_title, "\xe5\xaf\x86\xe7\xa0\x81:");
    } else if (ui_current_language() == LANG_RUSSIAN) {
        ui_label_set_text(&password_title, "\xd0\x9f\xd0\xb0\xd1\x80\xd0\xbe\xd0\xbb\xd1\x8c\x3a");
    } else {
        ui_label_set_text(&password_title, "Password:");
    }
}

void ui_password_screen_init(void)
{
    for (int i = 0; i < 8; i++) {
        ui_label_create(UI_SCREEN_PASSWORD, &pwd_labels[i], 0, PASSWORD_DIGIT_Y, PASSWORD_DIGIT_WIDTH, 20,
            "*", &songti_regular_20_font, ui_pwd_event);
        ui_set_focus_color(&pwd_labels[i].base, COLOR_RED);
    }

    ui_set_focus_control(&pwd_labels[0].base);
    ui_label_create(UI_SCREEN_PASSWORD, &password_title, 6, 1, 140, 24,
                "Password:", &songti_regular_20_font, ui_label_event);
    ui_screen_set_events(UI_SCREEN_PASSWORD, password_screen_enter, NULL);
}
