#include "main.h"

ui_label_t title, wifi_ip, port_title, port;
char wifi_ip_text[20] = "stop ";
bool g_wifi_status = false;

void dma_uart_tx_timer_callback(multi_timer_t *timer, void *user_data);

void ui_label_event_wifi(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;
    
    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ? 
                          ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl)) ?
                            ctrl->focus_text_color : ctrl->text_color;
        
        // lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);
        
        if (label->font && label->text) {
            lcd_draw_text(label->font, label->text, ctrl->x, ctrl->y, 
                         text_color, bg_color);
        }
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_CLICK) {
        if (g_wifi_status) {
            // multi_timer_start_periodic(&timer_tx_dma_uart, 1000, dma_uart_tx_timer_callback, NULL);
            multi_timer_start_once(&timer_tx_wifi_init, 500, timer_wifi_init_callback, NULL);
        } else {
            multi_timer_stop(&timer_tx_dma_uart);
        }
        ui_switch_screen(UI_SCREEN_SETTING_LIST);
    } else if (event == UI_EVENT_KEY_UP) {
        g_wifi_status = !g_wifi_status;
        if (g_wifi_status) {
            strcpy(wifi_ip_text, "start");
        } else {
            strcpy(wifi_ip_text, "stop ");
        }
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_KEY_DOWN) {
        g_wifi_status = !g_wifi_status;
        if (g_wifi_status) {
            strcpy(wifi_ip_text, "start");
        } else {
            strcpy(wifi_ip_text, "stop ");
        }
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_KEY_CONFIRM_HOLD) {
    }
}


void ui_wifi_screen_init(void)
{
    ui_label_create(UI_SCREEN_WIFI, &title, 2, 1, 160, 20, 
                "server ip:", &songti_regular_20_font, ui_label_event_wifi);

    ui_label_create(UI_SCREEN_WIFI, &wifi_ip, 2, songti_regular_20_font.height + 1, 160, 20, 
        wifi_ip_text, &songti_regular_20_font, ui_label_event_wifi);
    ui_set_text_color(&wifi_ip.base, COLOR_BRRED);
    ui_set_focus_color(&wifi_ip.base, COLOR_BRRED);

    ui_label_create(UI_SCREEN_WIFI, &port_title, 2, songti_regular_20_font.height * 2 + 1, 160, 20,     
                "server port:", &songti_regular_20_font, ui_label_event_wifi);
    ui_label_create(UI_SCREEN_WIFI, &port, 2, songti_regular_20_font.height * 3 + 1, 160, 20, 
                "8080", &songti_regular_20_font, ui_label_event_wifi);
    ui_set_text_color(&port.base, COLOR_BRRED);
    ui_set_focus_color(&port.base, COLOR_BRRED);

    ui_set_screen_focus_control(UI_SCREEN_WIFI, &wifi_ip.base);
}

void ui_wifi_set_ip(const char *ip_str)
{
    if (ip_str && wifi_ip.text) {
        strncpy(wifi_ip_text, ip_str, sizeof(wifi_ip_text) - 1);
        wifi_ip_text[sizeof(wifi_ip_text) - 1] = '\0';
        wifi_ip.base.dirty = UI_DIRTY;
    }
}
