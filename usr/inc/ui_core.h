#ifndef __UI_CORE_H
#define __UI_CORE_H

#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include "font_data.h"

#define UI_MAX_CONTROLS 20
#define UI_MAX_SCREENS 5
#define UI_DIRTY 1
#define UI_CLEAN 0

#define KEY_NONE 0
#define KEY_UP 1
#define KEY_DOWN 2
#define KEY_SELECT 3

#define LONG_PRESS_THRESHOLD_DEFAULT 20
#define UI_SCREEN_INDEX(id) ((id) - UI_SCREEN_START - 1)
typedef enum {
    UI_SCREEN_START = 40,
    UI_SCREEN_MAIN,
    UI_SCREEN_MAIN_LIST,
    UI_SCREEN_PRESET,
    UI_SCREEN_STATISTICS,
    UI_SCREEN_INFO,
    UI_SCREEN_DIAGNOSIS,
    UI_SCREEN_EXTENDED,
    UI_SCREEN_WIFI,
    UI_SCREEN_WIFI_AP,
    UI_SCREEN_WIFI_STATUS,
    UI_SCREEN_PASSWORD,
    UI_SCREEN_SETTING_LIST,
    UI_SCREEN_DATA_LOGGING_LIST,
    UI_SCREEN_POINT_CALI_LIST,
    UI_SCREEN_UNIT_SELECT_LIST,
    UI_SCREEN_LANGUAGE,
    UI_SCREEN_POINT_CALI,
    UI_SCREEN_FACTORY_CALI,
    UI_SCREEN_TTM,

    UI_SCREEN_COUNT
} ui_screen_id_t;

typedef enum {
    UI_CONTROL_LABEL,
    UI_CONTROL_BUTTON,
    UI_CONTROL_LIST,
    UI_CONTROL_SHAPE,  // 直线，矩形，填充矩形
    UI_CONTROL_SCROLLBAR,
    // UI_CONTROL_PROGRESS
} ui_control_type_t;

typedef enum {
    UI_EVENT_DRAW,
    UI_EVENT_FOCUS,
    UI_EVENT_CLICK,
    UI_EVENT_KEY_HOLD,
    UI_EVENT_KEY_CONFIRM_HOLD,
    UI_EVENT_KEY_UP,
    UI_EVENT_KEY_DOWN,
    UI_EVENT_KEY_UP_RELEASED,
    UI_EVENT_KEY_DOWN_RELEASED,
    UI_EVENT_KEY_UP_HOLD,
    UI_EVENT_KEY_DOWN_HOLD,
} ui_event_t;

typedef struct ui_control ui_control_t;
typedef void (*event_handler_t)(ui_control_t *ctrl, ui_event_t event);
struct ui_control {
    uint16_t text_color;
    uint16_t focus_text_color;
    uint16_t bg_color;
    uint16_t focus_bg_color;
    ui_control_type_t type;
    uint16_t x, y, width, height;
    event_handler_t event_handler;
    void (*click_callback)(void);
    ui_control_t *next;
    uint8_t visible;// 是否可见
    uint8_t dirty;// 是否需要更新
};

typedef struct {
    const char* en;
    const char* cn;
    const char* ru;
} language_text_t;

typedef enum {
    LANG_CHINESE,
    LANG_ENGLISH,
    LANG_RUSSIAN,
    LANG_COUNT
} ui_language_t;

typedef struct {
    ui_control_t base;
    const char *text;
    font_t *font;
} ui_button_t;

typedef struct {
    ui_control_t base;
    const char *text;
    font_t *font;
} ui_label_t;

typedef struct {
    ui_control_t base;
    // const char **items;
    const language_text_t *items;
    uint8_t item_count;
    uint8_t selected_index;
    uint8_t first_visible_index;
    uint8_t item_height;
    font_t *font;
} ui_list_t;

typedef struct {
    ui_control_t base;
    uint16_t color;
    uint16_t x2;
    uint16_t y2;
    bool is_filled;
} ui_shape_t;

typedef struct {
    ui_control_t base;
    uint16_t max_value;
    uint16_t current_value;
    uint16_t slider_color;
    uint8_t slider_width;
    uint8_t item_height;
    uint8_t visible_items;
    uint8_t total_items;
} ui_scrollbar_t;

typedef struct {
    ui_control_t *control_list;
    ui_control_t *focused_control;
    void (*on_enter)(void* param);
    void (*on_exit)(void);
    void* screen_param;
} ui_screen_t;

typedef enum {
    UI_STATE_NORMAL,
    UI_STATE_SELECTING
} ui_state_t;

extern ui_screen_t ui_screens[UI_SCREEN_COUNT - UI_SCREEN_START - 1];
extern ui_screen_id_t current_screen;

ui_language_t ui_current_language(void);
const char *ui_text(const language_text_t *text);
font_t *ui_resolve_font(font_t *font);
ui_screen_id_t ui_get_current_screen(void);
void ui_set_language(ui_language_t lang);
void toggle_language(void);

void ui_force_redraw_all(void);
void ui_draw_screen(void);
void ui_send_event_to_control(ui_control_t *ctrl, ui_event_t event);
void ui_send_click(void);
void ui_send_key_up(void);
void ui_send_key_down(void);
void ui_send_key_confirm_hold(void);
void ui_send_key_up_release(void);
void ui_send_key_down_release(void);
void ui_send_key_up_hold(void);
void ui_send_key_down_hold(void);

void ui_switch_screen_with_param(ui_screen_id_t screen_id, void* param);
void* ui_get_screen_param(ui_screen_id_t screen_id);
void ui_switch_screen(ui_screen_id_t screen_id);
void ui_switch_screen_with_focus(ui_screen_id_t screen_id, ui_control_t *focus_ctrl);
void ui_screen_set_events(ui_screen_id_t screen_id, void (*enter_cb)(void* param), void (*exit_cb)(void));
void ui_control_show(ui_control_t *ctrl);
void ui_control_hide(ui_control_t *ctrl);
void ui_set_click_callback(ui_control_t *ctrl, void (*cb)(void));
void ui_set_event_handler(ui_control_t *ctrl, event_handler_t cb);
void ui_set_size(ui_control_t *ctrl, uint16_t width, uint16_t height);
void ui_set_pos(ui_control_t *ctrl, uint16_t x, uint16_t y);

void ui_clear_focus(void);
bool ui_is_focused_control(const ui_control_t *ctrl);
void ui_set_focus_control(ui_control_t *ctrl);
void ui_set_screen_focus_control(ui_screen_id_t screen_id, ui_control_t *ctrl);
void ui_send_event_to_control(ui_control_t *ctrl, ui_event_t event);
void ui_switch_screen(ui_screen_id_t screen_id);

void ui_set_text_color(ui_control_t *ctrl, uint16_t color);
void ui_set_focus_color(ui_control_t *ctrl, uint16_t color);
void ui_set_bg_color(ui_control_t *ctrl, uint16_t color);
void ui_set_focus_bg_color(ui_control_t *ctrl, uint16_t color);

void ui_button_event(ui_control_t *ctrl, ui_event_t event);
void ui_button_create(ui_screen_id_t screen, ui_button_t *button, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                      const char *text, font_t *font, void (*click_cb)(void));
void ui_button_set_text(ui_button_t *button, const char *text);

void ui_label_event(ui_control_t *ctrl, ui_event_t event);
void ui_label_create(ui_screen_id_t screen, ui_label_t *label, uint16_t x, uint16_t y, 
                    uint16_t w, uint16_t h, const char *text, font_t *font, void (*event_cb)(ui_control_t*, ui_event_t));
void ui_label_set_text(ui_label_t *label, const char *text);

void ui_list_event(ui_control_t *ctrl, ui_event_t event);
void ui_list_create(ui_screen_id_t screen, ui_list_t *list, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                    const language_text_t *items, uint8_t item_count, font_t *font, void (*event_cb)(ui_control_t*, ui_event_t));
void ui_list_set_font(ui_list_t *list, font_t *font);
void ui_list_set_item_height(ui_list_t *list, uint8_t height);

void ui_shape_event(ui_control_t *ctrl, ui_event_t event);
void ui_shape_create(uint8_t screen, ui_shape_t *shape, uint16_t x1, uint16_t y1, 
                    uint16_t x2, uint16_t y2, uint16_t color, bool is_filled);
void ui_scrollbar_create(uint8_t screen_id, ui_scrollbar_t *scrollbar,
                        int16_t x, int16_t y, uint16_t width, uint16_t height,
                        uint8_t visible_items, uint8_t total_items, 
                        uint8_t item_height, uint8_t slider_width);

void ui_line_event(ui_control_t *ctrl, ui_event_t event);
void ui_line_create(uint8_t screen, ui_shape_t *line, uint16_t x1, uint16_t y1, 
                   uint16_t x2, uint16_t y2, uint16_t color);

void ui_setup(void);

extern ui_label_t torque, angle;

#endif
