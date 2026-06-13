#include "main.h"

extern multi_timer_t timer_key_hold;

ui_label_t title, wifi_ip, port_title, port, status_title, tcp_action;
char wifi_ip_text[20] = "192.168.001.001";
char wifi_port_text[8] = "2345";
char wifi_action_text[12] = "Connect";
bool g_wifi_status = false;

static uint16_t wifi_ip_octets[4] = {192, 168, 1, 1};
static uint16_t wifi_port_value = 2345;
static bool wifi_action_connect = true;
static uint8_t wifi_edit_field = 0;
static uint8_t wifi_last_edit_field = 0;
static bool wifi_full_redraw = true;

void dma_uart_tx_timer_callback(multi_timer_t *timer, void *user_data);

static void wifi_mark_full_dirty(void);

static void ui_wifi_screen_on_enter(void *param)
{
    (void)param;

    wifi_full_redraw = true;
    wifi_last_edit_field = wifi_edit_field;
    wifi_mark_full_dirty();
}

static void wifi_format_text(void)
{
    snprintf(wifi_ip_text, sizeof(wifi_ip_text), "%03u.%03u.%03u.%03u",
             (unsigned int)wifi_ip_octets[0],
             (unsigned int)wifi_ip_octets[1],
             (unsigned int)wifi_ip_octets[2],
             (unsigned int)wifi_ip_octets[3]);
    snprintf(wifi_port_text, sizeof(wifi_port_text), "%u", (unsigned int)wifi_port_value);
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
        snprintf(wifi_action_text, sizeof(wifi_action_text), "%s",
                 wifi_action_connect ? "Connect" : "Disconnect");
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
    lcd_draw_text(&songti_regular_20_font, wifi_action_text, ctrl->x, ctrl->y,
                  (wifi_edit_field == 5) ? COLOR_YELLOW : text_color, bg_color);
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
            lcd_draw_text(label->font, label->text, ctrl->x, ctrl->y, 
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
                g_wifi_status = true;
                wifi_set_server_endpoint(wifi_ip_text, wifi_port_value);
                multi_timer_start_once(&timer_tx_wifi_init, 500, timer_wifi_init_callback, NULL);
                set_wifi_status_client_connected();
            } else {
                g_wifi_status = false;
                wifi_tcp_disconnect();
                set_wifi_status_client_disconnected();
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
