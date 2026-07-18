#include "main.h"

extern multi_timer_t timer_key_hold;

ui_label_t title, wifi_ip, port_title, port, status_title, tcp_action;
ui_label_t ttm_title, ttm_status;
ui_label_t wifi_ap_title, wifi_ap_item[3];
ui_label_t wifi_status_page_title, wifi_status_ip_title, wifi_status_ip_value;
ui_label_t wifi_status_gateway_title, wifi_status_gateway_value;
ui_label_t wifi_status_netmask_title, wifi_status_netmask_value;
char wifi_ip_text[20] = "192.168.001.001";
char wifi_port_text[8] = "2345";
char wifi_action_text[24] = "Disconnect";
char ttm_status_text[4] = "OFF";
#define WIFI_SSID_MAX_LEN 32
#define WIFI_AP_TEXT_SIZE (WIFI_SSID_MAX_LEN + 4)
static char wifi_ap_text[3][WIFI_AP_TEXT_SIZE] = {"", "", ""};
static char wifi_ap_ssid[3][WIFI_SSID_MAX_LEN + 1] = {"", "", ""};
bool g_wifi_status = false;

static uint16_t wifi_ip_octets[4] = {192, 168, 1, 1};
static uint16_t wifi_port_value = 2345;
static bool wifi_action_connect = false;
static bool ttm_enabled = false;
static uint8_t wifi_ap_count = 0;
static uint8_t wifi_ap_selected = 0;
static uint8_t wifi_edit_field = 0;
static uint8_t wifi_last_edit_field = 0;
static bool wifi_full_redraw = true;
static multi_timer_t timer_wifi_ap_timeout;
static multi_timer_t timer_wifi_status_timeout;
static char wifi_status_ip_text[24] = "";
static char wifi_status_gateway_text[16] = "";
static char wifi_status_netmask_text[16] = "";
static bool wifi_status_received = false;

void dma_uart_tx_timer_callback(multi_timer_t *timer, void *user_data);

static void wifi_mark_full_dirty(void);
static void wifi_ap_mark_dirty(void);
static void wifi_update_action_text(void);

static void wifi_ap_timeout_callback(multi_timer_t *timer, void *user_data)
{
    (void)timer;
    (void)user_data;

    if (ui_get_current_screen() != UI_SCREEN_WIFI_AP) {
        return;
    }

    if (wifi_ap_count == 0U) {
        snprintf(wifi_ap_text[0], sizeof(wifi_ap_text[0]), "%s", (ui_current_language() == LANG_RUSSIAN) ? "\xd0\x9d\xd0\xb5\xd1\x82\x20\x41\x50" : "No access point");
        wifi_ap_item[0].base.dirty = UI_DIRTY;
    }
}

static void ui_wifi_screen_on_enter(void *param)
{
    (void)param;

    wifi_full_redraw = true;
    wifi_last_edit_field = wifi_edit_field;
    wifi_update_action_text();
    ui_label_set_text(&title, (ui_current_language() == LANG_RUSSIAN) ? "\x49\x50\x20\xd1\x81\xd0\xb5\xd1\x80\xd0\xb2\xd0\xb5\xd1\x80\xd0\xb0\x3a" : "server ip:");
    ui_label_set_text(&port_title, (ui_current_language() == LANG_RUSSIAN) ? "\xd0\x9f\xd0\xbe\xd1\x80\xd1\x82\x3a" : "server port:");
    ui_label_set_text(&status_title, (ui_current_language() == LANG_RUSSIAN) ? "\xd0\xa1\xd1\x82\xd0\xb0\xd1\x82\xd1\x83\xd1\x81\x3a" : "status:");
    wifi_mark_full_dirty();
    title.base.dirty = UI_DIRTY;
    port_title.base.dirty = UI_DIRTY;
}

static void wifi_update_action_text(void)
{
    if (ui_current_language() == LANG_RUSSIAN) {
        snprintf(wifi_action_text, sizeof(wifi_action_text), "%s",
                 wifi_action_connect ? "\xd0\x9f\xd0\xbe\xd0\xb4\xd0\xba\xd0\xbb\x2e" : "\xd0\x9e\xd1\x82\xd0\xba\xd0\xbb\x2e");
    } else {
        snprintf(wifi_action_text, sizeof(wifi_action_text), "%s",
                 wifi_action_connect ? "Connect" : "Disconnect");
    }
}

static void wifi_format_text(void)
{
    snprintf(wifi_ip_text, sizeof(wifi_ip_text), "%03u.%03u.%03u.%03u",
             (unsigned int)wifi_ip_octets[0],
             (unsigned int)wifi_ip_octets[1],
             (unsigned int)wifi_ip_octets[2],
             (unsigned int)wifi_ip_octets[3]);
    snprintf(wifi_port_text, sizeof(wifi_port_text), "%u", (unsigned int)wifi_port_value);
    wifi_update_action_text();
}

static void wifi_mark_dirty(void)
{
    if (wifi_edit_field < 4) {
        wifi_ip.base.dirty = UI_DIRTY;
    } else if (wifi_edit_field == 4) {
        port.base.dirty = UI_DIRTY;
    } else {
        tcp_action.base.dirty = UI_DIRTY;
    }
}

static void wifi_mark_full_dirty(void)
{
    wifi_full_redraw = true;
    wifi_ip.base.dirty = UI_DIRTY;
    port.base.dirty = UI_DIRTY;
    status_title.base.dirty = UI_DIRTY;
    tcp_action.base.dirty = UI_DIRTY;
}

static void wifi_adjust_current_field(int step)
{
    uint16_t *value = NULL;
    uint16_t max_value = 255;
    uint16_t min_value = 0;

    if (wifi_edit_field == 5) {
        wifi_action_connect = !wifi_action_connect;
        wifi_update_action_text();
        tcp_action.base.dirty = UI_DIRTY;
        return;
    }

    if (wifi_edit_field < 4) {
        value = &wifi_ip_octets[wifi_edit_field];
    } else {
        value = &wifi_port_value;
        max_value = 65535;
        min_value = 1;
    }

    if (step > 0) {
        if (*value + step <= max_value) {
            *value += step;
        } else {
            *value = max_value;
        }
    } else {
        uint16_t dec = (uint16_t)(-step);
        if (*value > min_value + dec) {
            *value -= dec;
        } else {
            *value = min_value;
        }
    }

    wifi_format_text();
    wifi_mark_dirty();
}

static void wifi_clamp_current_field(void)
{
    if (wifi_edit_field < 4) {
        if (wifi_ip_octets[wifi_edit_field] > 255) {
            wifi_ip_octets[wifi_edit_field] = 255;
        }
    }
}

static void timer_wifi_key_up_hold_callback(multi_timer_t *timer, void *user_data)
{
    wifi_adjust_current_field(10);
}

static void timer_wifi_key_down_hold_callback(multi_timer_t *timer, void *user_data)
{
    wifi_adjust_current_field(-10);
}

static void wifi_draw_ip_segment(ui_control_t *ctrl, uint8_t index, uint16_t text_color, uint16_t bg_color)
{
    char segment[5];
    uint16_t x = ctrl->x + index * 38;

    snprintf(segment, sizeof(segment), "%03u", (unsigned int)wifi_ip_octets[index]);
    lcd_fill_rect(x, ctrl->y, 30, ctrl->height, bg_color);
    lcd_draw_text(&songti_regular_20_font, segment, x, ctrl->y,
                  (wifi_edit_field == index) ? COLOR_YELLOW : text_color, bg_color);
}

static void wifi_draw_ip(ui_control_t *ctrl, uint16_t text_color, uint16_t bg_color)
{
    if (!wifi_full_redraw && wifi_last_edit_field < 4 && wifi_last_edit_field != wifi_edit_field) {
        wifi_draw_ip_segment(ctrl, wifi_last_edit_field, text_color, bg_color);
    }

    if (!wifi_full_redraw && wifi_edit_field < 4) {
        wifi_draw_ip_segment(ctrl, wifi_edit_field, text_color, bg_color);
        return;
    }

    lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);
    for (uint8_t i = 0; i < 4; i++) {
        wifi_draw_ip_segment(ctrl, i, text_color, bg_color);
        if (i < 3) {
            uint16_t x = ctrl->x + 30 + i * 38;
            lcd_draw_text(&songti_regular_20_font, ".", x, ctrl->y, text_color, bg_color);
        }
    }
}

static void wifi_draw_port(ui_control_t *ctrl, uint16_t text_color, uint16_t bg_color)
{
    lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);
    lcd_draw_text(&songti_regular_20_font, wifi_port_text, ctrl->x, ctrl->y,
                  (wifi_edit_field == 4) ? COLOR_YELLOW : text_color, bg_color);
}

static void wifi_draw_action(ui_control_t *ctrl, uint16_t text_color, uint16_t bg_color)
{
    lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);
    lcd_draw_text(ui_resolve_font(&songti_regular_20_font), wifi_action_text, ctrl->x, ctrl->y,
                  (wifi_edit_field == 5) ? COLOR_YELLOW : text_color, bg_color);
}

static uint16_t wifi_text_width(font_t *font, const char *text)
{
    const char *p = text;
    uint16_t total_width = 0;
    uint32_t code;

    if (font == NULL || text == NULL) {
        return 0;
    }

    while (*p != '\0') {
        uint16_t width = 0;
        uint16_t height = 0;
        const char *font_data;

        p = get_next_char_code(p, &code);
        font_data = get_char_data(code, font, &width, &height);
        if (font_data != NULL) {
            total_width += width;
        } else {
            total_width += (font->height / 2U);
        }
    }

    return total_width;
}

void ui_label_event_wifi(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;

    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ?
                          ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl)) ?
                            ctrl->focus_text_color : ctrl->text_color;

        if (ctrl == &wifi_ip.base) {
            wifi_draw_ip(ctrl, text_color, bg_color);
        } else if (ctrl == &port.base) {
            wifi_draw_port(ctrl, text_color, bg_color);
        } else if (ctrl == &tcp_action.base) {
            wifi_draw_action(ctrl, text_color, bg_color);
        } else if (label->font && label->text) {
            lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);
            lcd_draw_text(ui_resolve_font(label->font), label->text, ctrl->x, ctrl->y,
                         text_color, bg_color);
        }
        if (ctrl == &wifi_ip.base || ctrl == &port.base || ctrl == &tcp_action.base) {
            wifi_full_redraw = false;
            wifi_last_edit_field = wifi_edit_field;
        }
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_CLICK) {
        multi_timer_stop(&timer_key_hold);

        if (wifi_edit_field < 4) {
            wifi_last_edit_field = wifi_edit_field;
            wifi_edit_field++;
            if (wifi_edit_field == 4) {
                ui_set_focus_control(&port.base);
            }
            wifi_mark_full_dirty();
        } else if (wifi_edit_field == 4) {
            wifi_last_edit_field = wifi_edit_field;
            wifi_edit_field = 5;
            ui_set_focus_control(&tcp_action.base);
            wifi_mark_full_dirty();
        } else {
            wifi_last_edit_field = wifi_edit_field;
            wifi_edit_field = 0;
            ui_set_focus_control(&wifi_ip.base);

            if (wifi_action_connect) {
                char connect_ip[16];

                snprintf(connect_ip, sizeof(connect_ip), "%u.%u.%u.%u",
                         (unsigned int)wifi_ip_octets[0],
                         (unsigned int)wifi_ip_octets[1],
                         (unsigned int)wifi_ip_octets[2],
                         (unsigned int)wifi_ip_octets[3]);
                wifi_set_server_endpoint(connect_ip, wifi_port_value);
                wifi_tcp_connect(connect_ip, wifi_port_value);
            } else {
                wifi_tcp_disconnect();
            }

            ui_switch_screen(UI_SCREEN_SETTING_LIST);
        }
    } else if (event == UI_EVENT_KEY_UP) {
        wifi_adjust_current_field(1);
    } else if (event == UI_EVENT_KEY_DOWN) {
        wifi_adjust_current_field(-1);
    } else if (event == UI_EVENT_KEY_CONFIRM_HOLD) {
        multi_timer_stop(&timer_key_hold);
        wifi_last_edit_field = wifi_edit_field;
        wifi_edit_field = 0;
        ui_set_focus_control(&wifi_ip.base);
        ui_switch_screen(UI_SCREEN_SETTING_LIST);
    } else if (event == UI_EVENT_KEY_UP_HOLD) {
        if (wifi_edit_field == 5) {
            wifi_adjust_current_field(1);
            return;
        }
        if (wifi_edit_field < 4 && wifi_ip_octets[wifi_edit_field] % 10) {
            wifi_ip_octets[wifi_edit_field] += 10 - wifi_ip_octets[wifi_edit_field] % 10;
        } else if (wifi_edit_field == 4 && wifi_port_value % 10) {
            uint16_t delta = 10 - wifi_port_value % 10;
            if ((uint32_t)wifi_port_value + delta <= 65535U) {
                wifi_port_value += delta;
            } else {
                wifi_port_value = 65535;
            }
        }
        wifi_clamp_current_field();
        wifi_format_text();
        wifi_mark_dirty();
        multi_timer_start_periodic(&timer_key_hold, KEY_HOLD_INTERVAL_TIME_MS, timer_wifi_key_up_hold_callback, NULL);
    } else if (event == UI_EVENT_KEY_DOWN_HOLD) {
        if (wifi_edit_field == 5) {
            wifi_adjust_current_field(-1);
            return;
        }
        if (wifi_edit_field < 4 && wifi_ip_octets[wifi_edit_field] % 10) {
            wifi_ip_octets[wifi_edit_field] -= wifi_ip_octets[wifi_edit_field] % 10;
        } else if (wifi_edit_field == 4 && wifi_port_value % 10) {
            uint16_t delta = wifi_port_value % 10;
            wifi_port_value = (wifi_port_value > delta) ? (wifi_port_value - delta) : 1;
            if (wifi_port_value == 0) {
                wifi_port_value = 1;
            }
        }
        wifi_format_text();
        wifi_mark_dirty();
        multi_timer_start_periodic(&timer_key_hold, KEY_HOLD_INTERVAL_TIME_MS, timer_wifi_key_down_hold_callback, NULL);
    } else if (event == UI_EVENT_KEY_UP_RELEASED || event == UI_EVENT_KEY_DOWN_RELEASED) {
        multi_timer_stop(&timer_key_hold);
    }
}


void ui_wifi_screen_init(void)
{
    wifi_format_text();
    ui_screen_set_events(UI_SCREEN_WIFI, ui_wifi_screen_on_enter, NULL);

    ui_label_create(UI_SCREEN_WIFI, &title, 2, 1, 160, 20,
                "server ip:", &songti_regular_20_font, ui_label_event_wifi);

    ui_label_create(UI_SCREEN_WIFI, &wifi_ip, 2, songti_regular_20_font.height + 1, 160, 20,
        wifi_ip_text, &songti_regular_20_font, ui_label_event_wifi);
    ui_set_text_color(&wifi_ip.base, COLOR_BRRED);
    ui_set_focus_color(&wifi_ip.base, COLOR_BRRED);

    ui_label_create(UI_SCREEN_WIFI, &port_title, 2, songti_regular_20_font.height * 2 + 1, 160, 20,
                "server port:", &songti_regular_20_font, ui_label_event_wifi);
    ui_label_create(UI_SCREEN_WIFI, &port, 2, songti_regular_20_font.height * 3 + 1, 160, 20,
                wifi_port_text, &songti_regular_20_font, ui_label_event_wifi);
    ui_set_text_color(&port.base, COLOR_BRRED);
    ui_set_focus_color(&port.base, COLOR_BRRED);

    ui_label_create(UI_SCREEN_WIFI, &status_title, 2, songti_regular_20_font.height * 4 + 1, 160, 20,
                "status:", &songti_regular_20_font, ui_label_event_wifi);

    ui_label_create(UI_SCREEN_WIFI, &tcp_action, 2, songti_regular_20_font.height * 5 + 1, 160, 20,
                wifi_action_text, &songti_regular_20_font, ui_label_event_wifi);
    ui_set_text_color(&tcp_action.base, COLOR_BRRED);
    ui_set_focus_color(&tcp_action.base, COLOR_BRRED);

    ui_set_screen_focus_control(UI_SCREEN_WIFI, &wifi_ip.base);
}

void ui_wifi_ap_scan_begin(void)
{
    wifi_ap_count = 0;
    wifi_ap_selected = 0;
    snprintf(wifi_ap_text[0], sizeof(wifi_ap_text[0]), "%s", (ui_current_language() == LANG_RUSSIAN) ? "\xd0\xa1\xd0\xba\xd0\xb0\xd0\xbd\x2e\x2e\x2e" : "Scanning...");
    wifi_ap_ssid[0][0] = '\0';
    wifi_ap_text[1][0] = '\0';
    wifi_ap_text[2][0] = '\0';
    wifi_ap_ssid[1][0] = '\0';
    wifi_ap_ssid[2][0] = '\0';

    for (uint8_t i = 0; i < 3; i++) {
        wifi_ap_item[i].base.dirty = UI_DIRTY;
    }

    multi_timer_stop(&timer_wifi_ap_timeout);
    multi_timer_start_once(&timer_wifi_ap_timeout, 5000, wifi_ap_timeout_callback, NULL);
    wifi_scan_ap();
}

static void wifi_ap_mark_dirty(void)
{
    for (uint8_t i = 0; i < 3; i++) {
        wifi_ap_item[i].base.dirty = UI_DIRTY;
    }
}

void ui_wifi_ap_add_ap(const char *ssid)
{
    char display_text[WIFI_AP_TEXT_SIZE];

    if (ssid == NULL || wifi_ap_count >= 3) {
        return;
    }
    if (strlen(ssid) > WIFI_SSID_MAX_LEN) {
        return;
    }

    snprintf(display_text, sizeof(display_text), "%u %s", (unsigned int)(wifi_ap_count + 1U), ssid);
    if (wifi_text_width(&songti_regular_20_font, display_text) > 156U) {
        return;
    }

    if (wifi_ap_count == 0U) {
        multi_timer_stop(&timer_wifi_ap_timeout);
    }

    snprintf(wifi_ap_ssid[wifi_ap_count], sizeof(wifi_ap_ssid[wifi_ap_count]), "%s", ssid);
    snprintf(wifi_ap_text[wifi_ap_count], sizeof(wifi_ap_text[wifi_ap_count]), "%s", display_text);
    wifi_ap_item[wifi_ap_count].base.dirty = UI_DIRTY;
    wifi_ap_count++;
}

void ui_wifi_connect_selected_ap_password(const char *password)
{
    if (password == NULL || wifi_ap_selected >= wifi_ap_count) {
        return;
    }

    wifi_ap_connect(wifi_ap_ssid[wifi_ap_selected], password);
}

static void wifi_status_mark_dirty(void)
{
    wifi_status_ip_value.base.dirty = UI_DIRTY;
    wifi_status_gateway_value.base.dirty = UI_DIRTY;
    wifi_status_netmask_value.base.dirty = UI_DIRTY;
}

static void wifi_status_timeout_callback(multi_timer_t *timer, void *user_data)
{
    (void)timer;
    (void)user_data;

    if (wifi_status_received || ui_get_current_screen() != UI_SCREEN_WIFI_STATUS) {
        return;
    }

    snprintf(wifi_status_ip_text, sizeof(wifi_status_ip_text), "%s", (ui_current_language() == LANG_RUSSIAN) ? "\xd0\x9d\xd0\xb5\xd1\x82\x20\xd1\x81\xd0\xb2\xd1\x8f\xd0\xb7\xd0\xb8" : "Not connected...");
    wifi_status_gateway_text[0] = '\0';
    wifi_status_netmask_text[0] = '\0';
    wifi_status_mark_dirty();
}

static void ui_wifi_status_screen_on_enter(void *param)
{
    (void)param;

    ui_label_set_text(&wifi_status_page_title, "IP");
    ui_label_set_text(&wifi_status_ip_title, "ip:");
    ui_label_set_text(&wifi_status_gateway_title, (ui_current_language() == LANG_RUSSIAN) ? "gateway:" : "gateway:");
    ui_label_set_text(&wifi_status_netmask_title, (ui_current_language() == LANG_RUSSIAN) ? "netmask:" : "netmask:");

    wifi_status_received = false;
    snprintf(wifi_status_ip_text, sizeof(wifi_status_ip_text), "%s", (ui_current_language() == LANG_RUSSIAN) ? "\xd0\x97\xd0\xb0\xd0\xbf\xd1\x80\xd0\xbe\xd1\x81\x2e\x2e\x2e" : "Querying...");
    wifi_status_gateway_text[0] = '\0';
    wifi_status_netmask_text[0] = '\0';
    wifi_status_mark_dirty();

    wifi_query_sta();
    multi_timer_start_once(&timer_wifi_status_timeout, 3000, wifi_status_timeout_callback, NULL);
}

static void ui_wifi_status_screen_on_exit(void)
{
    multi_timer_stop(&timer_wifi_status_timeout);
}

void ui_wifi_status_set_field(const char *field, const char *value)
{
    char *target = NULL;
    size_t target_size = 0U;

    if (field == NULL || value == NULL) {
        return;
    }

    if (strcmp(field, "ip") == 0) {
        target = wifi_status_ip_text;
        target_size = sizeof(wifi_status_ip_text);
    } else if (strcmp(field, "gateway") == 0) {
        target = wifi_status_gateway_text;
        target_size = sizeof(wifi_status_gateway_text);
    } else if (strcmp(field, "netmask") == 0) {
        target = wifi_status_netmask_text;
        target_size = sizeof(wifi_status_netmask_text);
    } else {
        return;
    }

    snprintf(target, target_size, "%s", value);
    wifi_status_received = true;
    multi_timer_stop(&timer_wifi_status_timeout);
    wifi_status_mark_dirty();
}

static void ui_label_event_wifi_status(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;

    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_text_color : ctrl->text_color;

        if (ctrl == &wifi_status_ip_value.base &&
            (strcmp(wifi_status_ip_text, "Querying...") == 0 ||
             strcmp(wifi_status_ip_text, "Not connected...") == 0 ||
             strcmp(wifi_status_ip_text, "\xd0\x97\xd0\xb0\xd0\xbf\xd1\x80\xd0\xbe\xd1\x81\x2e\x2e\x2e") == 0 ||
             strcmp(wifi_status_ip_text, "\xd0\x9d\xd0\xb5\xd1\x82\x20\xd1\x81\xd0\xb2\xd1\x8f\xd0\xb7\xd0\xb8") == 0)) {
            bg_color = COLOR_YELLOW;
            text_color = COLOR_BLACK;
        }

        lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);
        if (label->font && label->text) {
            lcd_draw_text(ui_resolve_font(label->font), label->text, ctrl->x, ctrl->y, text_color, bg_color);
        }
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_CLICK || event == UI_EVENT_KEY_CONFIRM_HOLD) {
        ui_switch_screen(UI_SCREEN_SETTING_LIST);
    }
}

void ui_wifi_status_screen_init(void)
{
    ui_screen_set_events(UI_SCREEN_WIFI_STATUS, ui_wifi_status_screen_on_enter, ui_wifi_status_screen_on_exit);

    ui_label_create(UI_SCREEN_WIFI_STATUS, &wifi_status_page_title, 2, 0, 158, 18,
                    "IP", &songti_regular_20_font, ui_label_event_wifi_status);
    ui_label_create(UI_SCREEN_WIFI_STATUS, &wifi_status_ip_title, 2, 18, 158, 18,
                    "ip:", &songti_regular_20_font, ui_label_event_wifi_status);
    ui_label_create(UI_SCREEN_WIFI_STATUS, &wifi_status_ip_value, 8, 36, 150, 18,
                    wifi_status_ip_text, &songti_regular_20_font, ui_label_event_wifi_status);
    ui_label_create(UI_SCREEN_WIFI_STATUS, &wifi_status_gateway_title, 2, 57, 158, 18,
                    "gateway:", &songti_regular_20_font, ui_label_event_wifi_status);
    ui_label_create(UI_SCREEN_WIFI_STATUS, &wifi_status_gateway_value, 8, 75, 150, 18,
                    wifi_status_gateway_text, &songti_regular_20_font, ui_label_event_wifi_status);
    ui_label_create(UI_SCREEN_WIFI_STATUS, &wifi_status_netmask_title, 2, 108, 158, 18,
                    "netmask:", &songti_regular_20_font, ui_label_event_wifi_status);
    ui_label_create(UI_SCREEN_WIFI_STATUS, &wifi_status_netmask_value, 8, 126, 150, 18,
                    wifi_status_netmask_text, &songti_regular_20_font, ui_label_event_wifi_status);
    ui_control_hide(&wifi_status_netmask_title.base);
    ui_control_hide(&wifi_status_netmask_value.base);

    ui_set_screen_focus_control(UI_SCREEN_WIFI_STATUS, &wifi_status_page_title.base);
}

static void ui_wifi_ap_screen_on_enter(void *param)
{
    (void)param;
    ui_label_set_text(&wifi_ap_title, "WiFi AP");
    ui_wifi_ap_scan_begin();
}

static void ui_wifi_ap_screen_on_exit(void)
{
    multi_timer_stop(&timer_wifi_ap_timeout);
}

static void ui_label_event_wifi_ap(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;

    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_text_color : ctrl->text_color;

        if (ctrl == &wifi_ap_item[0].base &&
            (strcmp(wifi_ap_text[0], "Scanning...") == 0 ||
             strcmp(wifi_ap_text[0], "No access point") == 0 ||
             strcmp(wifi_ap_text[0], "\xd0\xa1\xd0\xba\xd0\xb0\xd0\xbd\x2e\x2e\x2e") == 0 ||
             strcmp(wifi_ap_text[0], "\xd0\x9d\xd0\xb5\xd1\x82\x20\x41\x50") == 0)) {
            bg_color = COLOR_YELLOW;
            text_color = COLOR_BLACK;
        }

        for (uint8_t i = 0; i < 3; i++) {
            if (ctrl == &wifi_ap_item[i].base && i == wifi_ap_selected) {
                bg_color = COLOR_YELLOW;
                text_color = COLOR_BLACK;
                break;
            }
        }

        lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);
        if (label->font && label->text) {
            lcd_draw_text(ui_resolve_font(label->font), label->text, ctrl->x, ctrl->y, text_color, bg_color);
        }
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_KEY_UP) {
        if (wifi_ap_count > 0U) {
            wifi_ap_selected = (wifi_ap_selected == 0U) ? (uint8_t)(wifi_ap_count - 1U) : (uint8_t)(wifi_ap_selected - 1U);
            wifi_ap_mark_dirty();
        }
    } else if (event == UI_EVENT_KEY_DOWN) {
        if (wifi_ap_count > 0U) {
            wifi_ap_selected = (uint8_t)((wifi_ap_selected + 1U) % wifi_ap_count);
            wifi_ap_mark_dirty();
        }
    } else if (event == UI_EVENT_CLICK) {
        if (wifi_ap_count > 0U) {
            ui_switch_screen_with_param(UI_SCREEN_PASSWORD, (void *)UI_SCREEN_WIFI_AP);
        }
    } else if (event == UI_EVENT_KEY_CONFIRM_HOLD) {
        ui_switch_screen(UI_SCREEN_SETTING_LIST);
    }
}

void ui_wifi_ap_screen_init(void)
{
    ui_screen_set_events(UI_SCREEN_WIFI_AP, ui_wifi_ap_screen_on_enter, ui_wifi_ap_screen_on_exit);

    ui_label_create(UI_SCREEN_WIFI_AP, &wifi_ap_title, 2, 1, 160, 20,
                    "WiFi AP", &songti_regular_20_font, ui_label_event_wifi_ap);

    ui_label_create(UI_SCREEN_WIFI_AP, &wifi_ap_item[0], 2, songti_regular_20_font.height * 2 + 1, 156, 20,
                    wifi_ap_text[0], &songti_regular_20_font, ui_label_event_wifi_ap);
    ui_label_create(UI_SCREEN_WIFI_AP, &wifi_ap_item[1], 2, songti_regular_20_font.height * 3 + 1, 156, 20,
                    wifi_ap_text[1], &songti_regular_20_font, ui_label_event_wifi_ap);
    ui_label_create(UI_SCREEN_WIFI_AP, &wifi_ap_item[2], 2, songti_regular_20_font.height * 4 + 1, 156, 20,
                    wifi_ap_text[2], &songti_regular_20_font, ui_label_event_wifi_ap);

    ui_set_screen_focus_control(UI_SCREEN_WIFI_AP, &wifi_ap_title.base);
}

static void ttm_set_enabled(bool enabled)
{
    ttm_enabled = enabled;
    snprintf(ttm_status_text, sizeof(ttm_status_text), "%s", ttm_enabled ? "ON" : "OFF");
    ttm_status.base.dirty = UI_DIRTY;
}

static void ui_ttm_screen_on_enter(void *param)
{
    (void)param;

    if (ui_current_language() == LANG_CHINESE) {
        ui_label_set_text(&ttm_title, "\xe9\x80\x8f\xe4\xbc\xa0:");
    } else if (ui_current_language() == LANG_RUSSIAN) {
        ui_label_set_text(&ttm_title, "\xd0\xa1\xd1\x82\xd0\xb0\xd1\x82\xd1\x83\xd1\x81\x20\x54\x54\x4d\x3a");
    } else {
        ui_label_set_text(&ttm_title, "TTM status:");
    }
}

static void ui_label_event_ttm(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;

    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_text_color : ctrl->text_color;

        lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);
        if (label->font && label->text) {
            lcd_draw_text(ui_resolve_font(label->font), label->text, ctrl->x, ctrl->y, text_color, bg_color);
        }
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_KEY_UP || event == UI_EVENT_KEY_DOWN) {
        ttm_set_enabled(!ttm_enabled);
    } else if (event == UI_EVENT_CLICK) {
        wifi_ttm_set(ttm_enabled);
        ui_switch_screen(UI_SCREEN_SETTING_LIST);
    }
}

void ui_ttm_screen_init(void)
{
    ui_screen_set_events(UI_SCREEN_TTM, ui_ttm_screen_on_enter, NULL);

    ui_label_create(UI_SCREEN_TTM, &ttm_title, 2, 1, 160, 20,
                    "TTM status:", &songti_regular_20_font, ui_label_event_ttm);

    ui_label_create(UI_SCREEN_TTM, &ttm_status, 22, songti_regular_20_font.height * 2 + 1, 160, 20,
                    ttm_status_text, &songti_regular_20_font, ui_label_event_ttm);
    ui_set_text_color(&ttm_status.base, COLOR_BRRED);
    ui_set_focus_color(&ttm_status.base, COLOR_YELLOW);

    ui_set_screen_focus_control(UI_SCREEN_TTM, &ttm_status.base);
}

void ui_wifi_set_ip(const char *ip_str)
{
    unsigned int octet0, octet1, octet2, octet3;

    if (ip_str && sscanf(ip_str, "%u.%u.%u.%u", &octet0, &octet1, &octet2, &octet3) == 4) {
        wifi_ip_octets[0] = (octet0 > 255U) ? 255U : (uint16_t)octet0;
        wifi_ip_octets[1] = (octet1 > 255U) ? 255U : (uint16_t)octet1;
        wifi_ip_octets[2] = (octet2 > 255U) ? 255U : (uint16_t)octet2;
        wifi_ip_octets[3] = (octet3 > 255U) ? 255U : (uint16_t)octet3;
        wifi_format_text();
        wifi_full_redraw = true;
        wifi_ip.base.dirty = UI_DIRTY;
    }
}
