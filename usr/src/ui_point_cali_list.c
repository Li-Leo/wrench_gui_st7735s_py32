#include "main.h"

ui_list_t point_cali_list;
const language_text_t point_cali_list_items[] = {
    {"PointCalibr. 1", "\xe7\x82\xb9\xe6\xa0\xa1\xe5\x87\x86\x20\x31", "\xd0\xa2\xd0\xbe\xd1\x87\xd0\xba\xd0\xb0\x20\xd0\xba\xd0\xb0\xd0\xbb\x2e\x20\x31"},
    {"PointCalibr. 2", "\xe7\x82\xb9\xe6\xa0\xa1\xe5\x87\x86\x20\x32", "\xd0\xa2\xd0\xbe\xd1\x87\xd0\xba\xd0\xb0\x20\xd0\xba\xd0\xb0\xd0\xbb\x2e\x20\x32"},
    {"PointCalibr. 3", "\xe7\x82\xb9\xe6\xa0\xa1\xe5\x87\x86\x20\x33", "\xd0\xa2\xd0\xbe\xd1\x87\xd0\xba\xd0\xb0\x20\xd0\xba\xd0\xb0\xd0\xbb\x2e\x20\x33"},
    {"PointCalibr. 4", "\xe7\x82\xb9\xe6\xa0\xa1\xe5\x87\x86\x20\x34", "\xd0\xa2\xd0\xbe\xd1\x87\xd0\xba\xd0\xb0\x20\xd0\xba\xd0\xb0\xd0\xbb\x2e\x20\x34"},
    {"PointCalibr. 5", "\xe7\x82\xb9\xe6\xa0\xa1\xe5\x87\x86\x20\x35", "\xd0\xa2\xd0\xbe\xd1\x87\xd0\xba\xd0\xb0\x20\xd0\xba\xd0\xb0\xd0\xbb\x2e\x20\x35"},
    {"Back", "\xe8\xbf\x94\xe5\x9b\x9e", "\xd0\x9d\xd0\xb0\xd0\xb7\xd0\xb0\xd0\xb4"}
};

extern uint8_t g_current_point_index;
extern ui_label_t title_point_cali;
extern ui_label_t expect_torque;

void ui_point_cali_list_event(ui_control_t *ctrl, ui_event_t event)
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
            
            uint16_t txt_color = (ui_is_focused_control(ctrl) && 
                                 item_index == list->selected_index)
                               ? ctrl->focus_text_color : ctrl->text_color;

            // if (list->font) {
            //     lcd_draw_text(ui_resolve_font(list->font), list->items[item_index], ctrl->x + 4, y_offset, txt_color, item_bg_color);
            // }
            if (list->font) {
                const char* text = ui_text(&point_cali_list_items[item_index]);
                lcd_draw_text(ui_resolve_font(list->font), text, ctrl->x + 4, y_offset, txt_color, item_bg_color);
            }
        }
    } else if (event == UI_EVENT_CLICK) {
        if (list->selected_index < list->item_count) {
            // const char *selected_item = list->items[list->selected_index];
            
            if (list->selected_index < 5) {
                g_current_point_index = list->selected_index;
                const char* text = ui_text(&point_cali_list_items[list->selected_index]);
                ui_label_set_text(&title_point_cali, text);
                ui_switch_screen_with_focus(UI_SCREEN_POINT_CALI, &expect_torque.base);
            } else {
                ui_switch_screen(UI_SCREEN_SETTING_LIST);
                multi_timer_start_once(&timer_save_usr_data, 100, timer_save_callback, (void*)USR_POINT_CALI_ID);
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

void ui_point_cali_list_init(void)
{
    ui_list_create(UI_SCREEN_POINT_CALI_LIST, &point_cali_list, 0, 0, 160, 128, point_cali_list_items,
                    sizeof(point_cali_list_items) / sizeof(point_cali_list_items[0]),
                    &songti_regular_20_font, ui_point_cali_list_event);
}
