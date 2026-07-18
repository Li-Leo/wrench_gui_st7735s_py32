#include "main.h"



void ui_list_event(ui_control_t *ctrl, ui_event_t event);

ui_list_t extended_list;

const language_text_t extended_list_items[] = {
    {"Settings", "\xe8\xae\xbe\xe7\xbd\xae", "\xd0\x9d\xd0\xb0\xd1\x81\xd1\x82\xd1\x80\xd0\xbe\xd0\xb9\xd0\xba\xd0\xb8"},
    {"Unlock", "\xe8\xa7\xa3\xe9\x94\x81", "\xd0\x9e\xd1\x82\xd0\xb2\xd1\x8f\xd0\xb7\xd0\xba\xd0\xb0"},
    {"Data logging", "\xe6\x97\xa5\xe5\xbf\x97", "\xd0\x96\xd1\x83\xd1\x80\xd0\xbd\xd0\xb0\xd0\xbb"},
    {"Lock", "\xe9\x94\x81\xe5\xae\x9a", "\xd0\x91\xd0\xbb\xd0\xbe\xd0\xba\x2e"},
    {"Back", "\xe8\xbf\x94\xe5\x9b\x9e", "\xd0\x9d\xd0\xb0\xd0\xb7\xd0\xb0\xd0\xb4"}
};

void ui_list_event_extended_list(ui_control_t *ctrl, ui_event_t event)
{
    ui_list_t *list = (ui_list_t *)ctrl;

    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ? 
                          ctrl->focus_bg_color : ctrl->bg_color;
        // lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);

        uint8_t visible_items = ctrl->height / list->item_height;
        
        if (list->selected_index < list->first_visible_index) {
            list->first_visible_index = list->selected_index;
        } else if (list->selected_index >= list->first_visible_index + visible_items) {
            list->first_visible_index = list->selected_index - visible_items + 1;
        }

        for (uint8_t i = 0; i < visible_items; i++) {
            uint8_t item_index = list->first_visible_index + i;
            if (item_index >= list->item_count) break;
            
            uint16_t y_offset = ctrl->y + i * list->item_height;
            uint16_t item_bg_color = (item_index == list->selected_index) ? 
                                   ctrl->focus_bg_color : ctrl->bg_color;
            // lcd_fill_rect(ctrl->x, y_offset, ctrl->width, list->item_height, item_bg_color);
            
            uint16_t txt_color = (ui_is_focused_control(ctrl) && 
                                 item_index == list->selected_index)
                               ? ctrl->focus_text_color : ctrl->text_color;

            // if (item_index == list->selected_index) {  //draw rect
            //     lcd_fill_rect(ctrl->x, y_offset, ctrl->width, list->item_height, item_bg_color);
            //     lcd_draw_rect(ctrl->x, y_offset, ctrl->width, list->item_height, txt_color);
            // }

            // if (list->font) {
            //     lcd_draw_text(ui_resolve_font(list->font), list->items[item_index], ctrl->x + 4, y_offset, txt_color, item_bg_color);
            // }
            if (list->font) {
                const char* text = ui_text(&extended_list_items[item_index]);
                lcd_draw_text(ui_resolve_font(list->font), text, ctrl->x + 4, y_offset, txt_color, item_bg_color);
            }
        }
    } else if (event == UI_EVENT_CLICK) {
        if (list->selected_index < list->item_count) {
            const char *selected_item = list->items[list->selected_index].en;
            
            if (strcmp(selected_item, "Settings") == 0) {
                ui_switch_screen(UI_SCREEN_SETTING_LIST);
            } else if (strcmp(selected_item, "Unlock") == 0) {
                // ui_switch_screen(UI_SCREEN_UNLOCK);
            } else if (strcmp(selected_item, "Data logging") == 0) {
                ui_switch_screen(UI_SCREEN_DATA_LOGGING_LIST);
            } else if (strcmp(selected_item, "Lock") == 0) {
                // ui_switch_screen(UI_SCREEN_LOCK);
            } else if (strcmp(selected_item, "Back") == 0) {
                ui_switch_screen(UI_SCREEN_MAIN_LIST);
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

void ui_extended_list_init(void)
{
    // creat list
    ui_list_create(UI_SCREEN_EXTENDED, &extended_list, 0, 0, 160, 128, extended_list_items, sizeof(extended_list_items) / sizeof(extended_list_items[0]),
                   &songti_regular_20_font, ui_list_event_extended_list);
}
