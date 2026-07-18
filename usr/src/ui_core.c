/*
 * Lightweight Embedded UI System
 * Features: Button, List, Slider, Progress Bar, Dynamic Refresh, Multi-Screen Support, Key Input Support, Custom Text Color, Control Show/Hide
 */
#include "main.h"

// ================= UI Core =================
ui_screen_t ui_screens[UI_SCREEN_COUNT - UI_SCREEN_START - 1];
ui_screen_id_t current_screen = UI_SCREEN_MAIN;
ui_language_t g_current_language;

// ================= UI Core Functions =================
ui_language_t ui_current_language(void)
{
    return g_current_language;
}

const char *ui_text(const language_text_t *text)
{
    if (text == NULL) {
        return "";
    }

    switch (g_current_language) {
        case LANG_CHINESE:
            return text->cn ? text->cn : text->en;
        case LANG_RUSSIAN:
            return text->ru ? text->ru : text->en;
        case LANG_ENGLISH:
        default:
            return text->en ? text->en : "";
    }
}

font_t *ui_resolve_font(font_t *font)
{
    if (g_current_language == LANG_RUSSIAN && font == &songti_regular_20_font) {
        return &dengxian_regular_20_font;
    }
    return font;
}

void ui_set_language(ui_language_t lang)
{
    if (lang >= LANG_COUNT) {
        lang = LANG_CHINESE;
    }

    if (g_current_language != lang) {
        g_current_language = lang;
        ui_force_redraw_all();
    }
}

void toggle_language(void)
{
    ui_language_t next = (ui_language_t)(g_current_language + 1);
    if (next >= LANG_COUNT) {
        next = LANG_CHINESE;
    }
    ui_set_language(next);
}

void ui_init(void) {
    memset(ui_screens, 0, sizeof(ui_screens));
}

ui_screen_id_t ui_get_current_screen(void) {
    return current_screen;
}

void ui_add_control(ui_screen_id_t screen, ui_control_t *ctrl) {
    ctrl->next = NULL;
    if (ui_screens[UI_SCREEN_INDEX(screen)].control_list == NULL) {
        ui_screens[UI_SCREEN_INDEX(screen)].control_list = ctrl;
        ui_screens[UI_SCREEN_INDEX(screen)].focused_control = ctrl;
    } else {
        ui_control_t *p = ui_screens[UI_SCREEN_INDEX(screen)].control_list;
        while (p->next) p = p->next;
        p->next = ctrl;
    }
    ctrl->visible = 1;     // 默认显示
    ctrl->dirty = UI_DIRTY;
}

void ui_control_init(ui_control_t *ctrl, uint8_t screen_id,
                    int16_t x, int16_t y, uint16_t width, uint16_t height)
{
    ctrl->x = x;
    ctrl->y = y;
    ctrl->width = width;
    ctrl->height = height;
    ctrl->visible = 1;
    ctrl->dirty = UI_DIRTY;
    ctrl->text_color = COLOR_WHITE;
    ctrl->focus_text_color = COLOR_RED;
    ctrl->bg_color = COLOR_BLACK;
    ctrl->focus_bg_color = COLOR_BLACK;
    ui_add_control(screen_id, ctrl);
}

void ui_force_redraw_all(void)
{
    for (int screen = 0; screen < UI_SCREEN_INDEX(UI_SCREEN_COUNT); screen++) {
        ui_control_t *ctrl = ui_screens[screen].control_list;
        while (ctrl) {
            ctrl->dirty = UI_DIRTY;
            ctrl = ctrl->next;
        }
    }
}

void ui_draw_screen(void) {
    ui_control_t *ctrl = ui_screens[UI_SCREEN_INDEX(current_screen)].control_list;
    while (ctrl) {
       if (ctrl->visible && ctrl->dirty && ctrl->event_handler) {
            ctrl->event_handler(ctrl, UI_EVENT_DRAW);
            ctrl->dirty = UI_CLEAN;
        }
        ctrl = ctrl->next;
    }
}

bool ui_focus_next(void) {
    ui_screen_t *screen = &ui_screens[UI_SCREEN_INDEX(current_screen)];
    if (!screen->focused_control) return false;

    ui_control_t *start = screen->focused_control;
    ui_control_t *p = start->next ? start->next : screen->control_list;

    while (p != start && p->visible == 0) {
        p = p->next ? p->next : screen->control_list;
    }

    if (p->visible && p != start) {
        screen->focused_control = p;
        if (screen->focused_control->event_handler) {
            screen->focused_control->event_handler(screen->focused_control, UI_EVENT_FOCUS);
        }
        return true;
    }
    return false;
}
void ui_set_screen_focus_control(ui_screen_id_t screen_id, ui_control_t *ctrl)
{
    if (screen_id <= UI_SCREEN_START || screen_id >= UI_SCREEN_COUNT) return;

    if (ctrl) {
        ui_control_t *p = ui_screens[UI_SCREEN_INDEX(screen_id)].control_list;
        while(p && p != ctrl) {
            p = p->next;
        }
        if (!p || p->visible == 0) return;
    }

    ui_screen_t *screen = &ui_screens[UI_SCREEN_INDEX(screen_id)];
    screen->focused_control = ctrl;

    if (ctrl && ctrl->event_handler) {
        ctrl->event_handler(ctrl, UI_EVENT_FOCUS);
    }

    if (!ctrl) {
        ui_force_redraw_all();
    }
}

void ui_set_focus_control(ui_control_t *ctrl)
{
    ui_set_screen_focus_control(current_screen, ctrl);
}

void ui_clear_focus(void)
{
    ui_screen_t *screen = &ui_screens[UI_SCREEN_INDEX(current_screen)];
    screen->focused_control = NULL;
    ui_force_redraw_all();
}


bool ui_is_focused_control(const ui_control_t *ctrl)
{
    if (ctrl == NULL || ui_screens[UI_SCREEN_INDEX(current_screen)].focused_control == NULL) {
        return false;
    }
    return (ui_screens[UI_SCREEN_INDEX(current_screen)].focused_control == ctrl);
}


void ui_send_event_to_control(ui_control_t *ctrl, ui_event_t event)
{
    if (ctrl && ctrl->event_handler) {
        ctrl->event_handler(ctrl, event);
        ctrl->dirty = UI_DIRTY;
    }
}

void ui_set_click_callback(ui_control_t *ctrl, void (*cb)(void)) {
    if (ctrl) {
        ctrl->click_callback = cb;
    }
}

void ui_set_event_handler(ui_control_t *ctrl, event_handler_t cb) {
    if (ctrl) {
        ctrl->event_handler = cb;
    }
}

void ui_send_click(void)
{
    ui_send_event_to_control(ui_screens[UI_SCREEN_INDEX(current_screen)].focused_control, UI_EVENT_CLICK);
}
void ui_send_key_confirm_hold(void)
{
    ui_send_event_to_control(ui_screens[UI_SCREEN_INDEX(current_screen)].focused_control, UI_EVENT_KEY_CONFIRM_HOLD);
}

void ui_send_key_up(void)
{
    ui_send_event_to_control(ui_screens[UI_SCREEN_INDEX(current_screen)].focused_control, UI_EVENT_KEY_UP);
}

void ui_send_key_down(void)
{
    ui_send_event_to_control(ui_screens[UI_SCREEN_INDEX(current_screen)].focused_control, UI_EVENT_KEY_DOWN);
}

void ui_send_key_up_release(void)
{
    ui_send_event_to_control(ui_screens[UI_SCREEN_INDEX(current_screen)].focused_control, UI_EVENT_KEY_UP_RELEASED);
}

void ui_send_key_down_release(void)
{
    ui_send_event_to_control(ui_screens[UI_SCREEN_INDEX(current_screen)].focused_control, UI_EVENT_KEY_DOWN_RELEASED);
}

void ui_send_key_up_hold(void)
{
    ui_send_event_to_control(ui_screens[UI_SCREEN_INDEX(current_screen)].focused_control, UI_EVENT_KEY_UP_HOLD);
}

void ui_send_key_down_hold(void)
{
    ui_send_event_to_control(ui_screens[UI_SCREEN_INDEX(current_screen)].focused_control, UI_EVENT_KEY_DOWN_HOLD);
}

void ui_switch_screen_with_param(ui_screen_id_t screen_id, void* param)
{
    if (screen_id <= UI_SCREEN_START || screen_id >= UI_SCREEN_COUNT) return;

    if (ui_screens[UI_SCREEN_INDEX(current_screen)].on_exit) {
        ui_screens[UI_SCREEN_INDEX(current_screen)].on_exit();
    }

    lcd_fill_rect(0, 0, LCD_WIDTH, LCD_HEIGHT, COLOR_BLACK);

    ui_screens[UI_SCREEN_INDEX(screen_id)].screen_param = param;
    if (ui_screens[UI_SCREEN_INDEX(screen_id)].on_enter) {
        ui_screens[UI_SCREEN_INDEX(screen_id)].on_enter(param);
    }

    current_screen = screen_id;
    ui_control_t *ctrl = ui_screens[UI_SCREEN_INDEX(current_screen)].control_list;
    while (ctrl) {
        ctrl->dirty = UI_DIRTY;
        ctrl = ctrl->next;
    }
}

void* ui_get_screen_param(ui_screen_id_t screen_id)
{
    if (screen_id >= UI_SCREEN_COUNT) return NULL;
    return ui_screens[UI_SCREEN_INDEX(screen_id)].screen_param;
}

void ui_switch_screen_with_focus(ui_screen_id_t screen_id, ui_control_t *focus_ctrl)
{
    if (screen_id <= UI_SCREEN_START || screen_id >= UI_SCREEN_COUNT) return;

    if (ui_screens[UI_SCREEN_INDEX(current_screen)].on_exit) {
        ui_screens[UI_SCREEN_INDEX(current_screen)].on_exit();
    }

    lcd_fill_rect(0, 0, LCD_WIDTH, LCD_HEIGHT, COLOR_BLACK);

    if (ui_screens[UI_SCREEN_INDEX(screen_id)].on_enter) {
        ui_screens[UI_SCREEN_INDEX(screen_id)].on_enter(NULL);
    }

    current_screen = screen_id;
    ui_control_t *ctrl = ui_screens[UI_SCREEN_INDEX(current_screen)].control_list;
    while (ctrl) {
        ctrl->dirty = UI_DIRTY;
        ctrl = ctrl->next;
    }

    if (focus_ctrl) {
        ui_control_t *p = ui_screens[UI_SCREEN_INDEX(current_screen)].control_list;
        while(p) {
            if(p == focus_ctrl) {
                ui_set_focus_control(focus_ctrl);
                break;
            }
            p = p->next;
        }
    }
}

void ui_switch_screen(ui_screen_id_t screen_id)
{
    ui_switch_screen_with_focus(screen_id, NULL);
}

void ui_screen_set_events(ui_screen_id_t screen_id, void (*enter_cb)(void* param), void (*exit_cb)(void))
{
    if (screen_id <= UI_SCREEN_START || screen_id >= UI_SCREEN_COUNT) return;

    ui_screens[UI_SCREEN_INDEX(screen_id)].on_enter = enter_cb;
    ui_screens[UI_SCREEN_INDEX(screen_id)].on_exit = exit_cb;
}

void ui_set_text_color(ui_control_t *ctrl, uint16_t color)
{
    if (ctrl) {
        ctrl->text_color = color;
        ctrl->dirty = UI_DIRTY;
    }
}

void ui_set_focus_color(ui_control_t *ctrl, uint16_t color)
{
    if (ctrl) {
        ctrl->focus_text_color = color;
        ctrl->dirty = UI_DIRTY;
    }
}

void ui_set_bg_color(ui_control_t *ctrl, uint16_t color) {
    if (ctrl) {
        ctrl->bg_color = color;
        ctrl->dirty = UI_DIRTY;
    }
}

void ui_set_focus_bg_color(ui_control_t *ctrl, uint16_t color) {
    if (ctrl) {
        ctrl->focus_bg_color = color;
        ctrl->dirty = UI_DIRTY;
    }
}

void ui_set_pos(ui_control_t *ctrl, uint16_t x, uint16_t y) {
    if (ctrl) {
        lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, ctrl->bg_color);

        ctrl->x = x;
        ctrl->y = y;
        ctrl->dirty = UI_DIRTY;
    }
}

void ui_set_size(ui_control_t *ctrl, uint16_t width, uint16_t height) {
    if (ctrl) {
        lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, ctrl->bg_color);

        ctrl->width = width;
        ctrl->height = height;
        ctrl->dirty = UI_DIRTY;
    }
}

// ================= Control Show/Hide =================

void ui_control_show(ui_control_t *ctrl) {
    if (ctrl && !ctrl->visible) {
        ctrl->visible = 1;
        ctrl->dirty = UI_DIRTY;
    }
}

void ui_control_hide(ui_control_t *ctrl) {
    if (ctrl && ctrl->visible) {
        lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, ctrl->bg_color);
        ctrl->visible = 0;
        ctrl->dirty = UI_DIRTY;
    }
}

// ================= Button Control =================

void ui_button_event(ui_control_t *ctrl, ui_event_t event)
{
    ui_button_t *btn = (ui_button_t *)ctrl;
    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ?
                            ctrl->focus_bg_color : ctrl->bg_color;
        lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);

        uint16_t text_color = (ui_is_focused_control(ctrl)) ?
                            ctrl->focus_text_color : ctrl->text_color;
        // lcd_draw_text_color(ctrl->x + 4, ctrl->y + 4, btn->text, text_color);
        lcd_draw_text(ui_resolve_font(btn->font), btn->text, ctrl->x + 4, ctrl->y + 4, text_color, bg_color);
    } else if (event == UI_EVENT_FOCUS) {
        // lcd_draw_rect(ctrl->x - 2, ctrl->y - 2, ctrl->width + 4, ctrl->height + 4, 0xF800);
        ctrl->dirty = UI_DIRTY;
    }
}

void ui_button_create(ui_screen_id_t screen, ui_button_t *button, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                      const char *text, font_t *font, void (*click_cb)(void))
{
    button->base.type = UI_CONTROL_BUTTON;
    button->base.x = x;
    button->base.y = y;
    button->base.width = w;
    button->base.height = h;
    button->base.visible = 1;
    button->base.text_color = COLOR_WHITE;
    button->base.focus_text_color = COLOR_RED;
    button->base.bg_color = COLOR_BLACK;
    button->base.focus_bg_color = COLOR_BLACK;
    button->base.event_handler = ui_button_event;
    button->base.click_callback = click_cb;

    button->text = text;
    button->font = font;

    ui_add_control(screen, &button->base);
}

void ui_button_set_text(ui_button_t *button, const char *text)
{
    if (button) {
        button->text = text;
        button->base.dirty = UI_DIRTY;
    }
}

// ================= Label Control =================

void ui_label_event(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;
    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ?
                            ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl)) ?
                            ctrl->focus_text_color : ctrl->text_color;

        // lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);

        if (label->font && label->text) {
            lcd_draw_text(ui_resolve_font(label->font), label->text, ctrl->x, ctrl->y,
                        text_color, bg_color);
        }
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;

    } else if (event == UI_EVENT_KEY_UP) {

    } else if (event == UI_EVENT_KEY_DOWN) {

    } else if (event ==  UI_EVENT_CLICK) {

    }
}

void ui_label_create(ui_screen_id_t screen, ui_label_t *label, uint16_t x, uint16_t y,
                    uint16_t w, uint16_t h, const char *text, font_t *font, void (*event_cb)(ui_control_t*, ui_event_t))
{
    label->base.type = UI_CONTROL_LABEL;
    label->base.x = x;
    label->base.y = y;
    label->base.width = w;
    label->base.height = h;
    label->base.visible = 1;
    label->base.text_color = COLOR_WHITE;
    label->base.focus_text_color = COLOR_RED;
    label->base.bg_color = COLOR_BLACK;
    label->base.focus_bg_color = COLOR_BLACK;
    label->base.event_handler = event_cb;
    label->text = text;
    label->font = font;

    ui_add_control(screen, &label->base);
}

void ui_label_set_text(ui_label_t *label, const char *text)
{
    if (label) {
        label->text = text;
        label->base.dirty = UI_DIRTY;
    }
}

// ================= List Control =================

void ui_list_event(ui_control_t *ctrl, ui_event_t event)
{
    ui_list_t *list = (ui_list_t *)ctrl;

    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ?
                          ctrl->focus_bg_color : ctrl->bg_color;
        lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);

        uint8_t visible_items = ctrl->height / list->item_height;

        if (list->selected_index < list->first_visible_index) {
            list->first_visible_index = list->selected_index;
        } else if (list->selected_index >= list->first_visible_index + visible_items) {
            list->first_visible_index = list->selected_index - visible_items + 1;
        }

        for (uint8_t i = 0; i < visible_items; i++) {
            uint8_t item_index = list->first_visible_index + i;
            if (item_index >= list->item_count) break;

//            uint16_t y_offset = ctrl->y + i * list->item_height;
//            uint16_t item_bg_color = (item_index == list->selected_index) ?
//                                   ctrl->focus_bg_color : ctrl->bg_color;
            // lcd_fill_rect(ctrl->x, y_offset, ctrl->width, list->item_height, item_bg_color);

//            uint16_t txt_color = (ui_is_focused_control(ctrl) &&
//                                 item_index == list->selected_index)
//                               ? ctrl->focus_text_color : ctrl->text_color;

            // if (item_index == list->selected_index) {  //draw rect
            //     lcd_fill_rect(ctrl->x, y_offset, ctrl->width, list->item_height, item_bg_color);
            //     lcd_draw_rect(ctrl->x, y_offset, ctrl->width, list->item_height, txt_color);
            // }

            if (list->font) {
                // lcd_draw_text(list->font, list->items[item_index], ctrl->x + 4, y_offset, txt_color, item_bg_color);
            }
        }
    } else if (event == UI_EVENT_CLICK) {
        if (list->selected_index < list->item_count) {
            const char *selected_item = list->items[list->selected_index].en;

            if (strcmp(selected_item, "Preset") == 0) {
                // ui_switch_screen(UI_SCREEN_PRESET);
            } else if (strcmp(selected_item, "Statistics") == 0) {
                // ui_switch_screen(UI_SCREEN_STATISTICS);
            } else if (strcmp(selected_item, "Information") == 0) {
                // ui_switch_screen(UI_SCREEN_INFO);
            } else if (strcmp(selected_item, "Diagnosis") == 0) {
                // ui_switch_screen(UI_SCREEN_DIAGNOSIS);
            } else if (strcmp(selected_item, "Extended") == 0) {
                ui_switch_screen(UI_SCREEN_EXTENDED);
            } else if (strcmp(selected_item, "Back") == 0) {
                ui_switch_screen(UI_SCREEN_MAIN);
            }
        }
    } else if (event == UI_EVENT_KEY_UP) {
        if (list->selected_index > 0) {
            list->selected_index--;
        }
        else {
            list->selected_index = list->item_count - 1;
        }
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_KEY_DOWN) {
        if (list->selected_index < list->item_count - 1) {
            list->selected_index++;
        }
        else {
            list->selected_index = 0;
        }
        ctrl->dirty = UI_DIRTY;
    }
}

void ui_list_create(ui_screen_id_t screen, ui_list_t *list, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                    const language_text_t *items, uint8_t item_count, font_t *font, void (*event_cb)(ui_control_t*, ui_event_t))
{

    list->base.type = UI_CONTROL_LIST;
    list->base.x = x;
    list->base.y = y;
    list->base.width = w;
    list->base.height = h;
    list->base.visible = 1;
    list->base.text_color = COLOR_WHITE;
    list->base.focus_text_color = COLOR_RED;
    list->base.bg_color = COLOR_BLACK;
    list->base.focus_bg_color = COLOR_BLACK;
    list->base.event_handler = event_cb;

    list->font = font;
    list->items = items;
    list->item_height = font->height;
    list->item_count = item_count;
    list->selected_index = 0;

    ui_add_control(screen, &list->base);
}

void ui_list_set_font(ui_list_t *list, font_t *font)
{
    if (list) {
        list->font = font;
        list->base.dirty = UI_DIRTY;
    }
}

void ui_list_set_item_height(ui_list_t *list, uint8_t height)
{
    if (list) {
        list->item_height = height;
        list->base.dirty = UI_DIRTY;
    }
}

// ================= Shape Control =================

void ui_shape_event(ui_control_t *ctrl, ui_event_t event)
{
    ui_shape_t *shape = (ui_shape_t *)ctrl;
    if (event == UI_EVENT_DRAW) {
        if (shape->is_filled) {
            lcd_fill_rect(ctrl->x, ctrl->y, shape->x2 - ctrl->x, shape->y2 - ctrl->y, shape->color);
        } else {
            lcd_draw_rect(ctrl->x, ctrl->y, shape->x2 - ctrl->x, shape->y2 - ctrl->y, shape->color);
        }
    }
}

void ui_shape_create(uint8_t screen, ui_shape_t *shape, uint16_t x1, uint16_t y1,
                    uint16_t x2, uint16_t y2, uint16_t color, bool is_filled)
{
    shape->base.type = UI_CONTROL_SHAPE;
    shape->base.x = x1;
    shape->base.y = y1;
    shape->base.width = x2 - x1;
    shape->base.height = y2 - y1;
    shape->base.visible = 1;
    shape->base.event_handler = ui_shape_event;

    shape->x2 = x2;
    shape->y2 = y2;
    shape->color = color;
    shape->is_filled = is_filled;

    ui_add_control(screen, &shape->base);
}

// ================= Line Control =================

void ui_line_event(ui_control_t *ctrl, ui_event_t event)
{
    ui_shape_t *line = (ui_shape_t *)ctrl;
    if (event == UI_EVENT_DRAW) {
        lcd_draw_line(ctrl->x, ctrl->y, line->x2, line->y2, line->color);
    }
}

void ui_line_create(uint8_t screen, ui_shape_t *line, uint16_t x1, uint16_t y1,
                   uint16_t x2, uint16_t y2, uint16_t color)
{
    line->base.type = UI_CONTROL_SHAPE;
    line->base.x = x1;
    line->base.y = y1;
    line->base.width = abs(x2 - x1);
    line->base.height = abs(y2 - y1);
    line->base.visible = 1;
    line->base.event_handler = ui_line_event;

    line->x2 = x2;
    line->y2 = y2;
    line->color = color;
    line->is_filled = false;

    ui_add_control(screen, &line->base);
}

// ================= Scrollbar Control =================
void ui_scrollbar_event(ui_control_t *ctrl, ui_event_t event)
{
    ui_scrollbar_t *scrollbar = (ui_scrollbar_t *)ctrl;

    if (event == UI_EVENT_DRAW) {
        const uint8_t SLIDER_MIN = 10;
        const uint8_t SLIDER_MAX = 40;

        lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, ctrl->bg_color);

        uint8_t slider_height = (ctrl->height * scrollbar->visible_items) / scrollbar->total_items;

        slider_height = (slider_height < SLIDER_MIN) ? SLIDER_MIN :
                       (slider_height > SLIDER_MAX) ? SLIDER_MAX : slider_height;

        uint16_t slider_pos = 0;
        if (scrollbar->max_value > 0) {
            slider_pos = (ctrl->height - slider_height) * scrollbar->current_value / scrollbar->max_value;
        }

        lcd_fill_rect(ctrl->x, ctrl->y + slider_pos,
                     scrollbar->slider_width, slider_height,
                     scrollbar->slider_color);
    }
}

void ui_scrollbar_create(uint8_t screen_id, ui_scrollbar_t *scrollbar,
                        int16_t x, int16_t y, uint16_t width, uint16_t height,
                        uint8_t visible_items, uint8_t total_items,
                        uint8_t item_height, uint8_t slider_width)

{
    ui_control_init(&scrollbar->base, screen_id, x, y, width, height);
    scrollbar->base.event_handler = ui_scrollbar_event;
    scrollbar->slider_width = slider_width;
    scrollbar->slider_color = COLOR_WHITE;
    scrollbar->visible_items = visible_items;
    scrollbar->total_items = total_items;
    scrollbar->item_height = item_height;

}

// ================= Setup =================
void ui_setup(void)
{
    ui_init();

    ui_main_list_init();
    ui_password_screen_init();
    ui_extended_list_init();
    ui_setting_list_init();
    ui_data_logging_list_init();
    ui_wifi_ap_screen_init();
    ui_wifi_status_screen_init();
    ui_wifi_screen_init();
    ui_ttm_screen_init();
    ui_unit_select_list_init();
    ui_point_cali_list_init();
    ui_point_cali_screen_init();
    ui_factory_cali_screen_init();
    ui_language_select_list_init();
    ui_main_screen_init();

    ui_switch_screen(UI_SCREEN_MAIN);
}

