#include "main.h"


ui_list_t language_select_list;

static language_text_t language_list_items[] = {
    {"\xe4\xb8\xad\xe6\x96\x87", "\xe4\xb8\xad\xe6\x96\x87", "\xd0\x9a\xd0\xb8\xd1\x82\xd0\xb0\xd0\xb9\xd1\x81\xd0\xba\xd0\xb8\xd0\xb9"},
    {"English", "English", "\xd0\x90\xd0\xbd\xd0\xb3\xd0\xbb\xd0\xb8\xd0\xb9\xd1\x81\xd0\xba\xd0\xb8\xd0\xb9"},
    {"\xd0\xa0\xd1\x83\xd1\x81\xd1\x81\xd0\xba\xd0\xb8\xd0\xb9", "\xd0\xa0\xd1\x83\xd1\x81\xd1\x81\xd0\xba\xd0\xb8\xd0\xb9", "\xd0\xa0\xd1\x83\xd1\x81\xd1\x81\xd0\xba\xd0\xb8\xd0\xb9"},
    // {"Back",    "\xe8\xbf\x94\xe5\x9b\x9e", "\xd0\x9d\xd0\xb0\xd0\xb7\xd0\xb0\xd0\xb4"}
};

void ui_list_event_language_select(ui_control_t *ctrl, ui_event_t event)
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

            if (list->font) {
                const char* text = language_list_items[item_index].en;

                lcd_draw_text(ui_resolve_font(list->font), text, ctrl->x + 4, y_offset, txt_color, item_bg_color);
            }
        }
    } else if (event == UI_EVENT_CLICK) {
        if (list->selected_index < list->item_count) {
            // const char *selected_item = list->items[list->selected_index];

            if (list->selected_index < 3) {
                switch (list->selected_index) {
                    case 0:
                        usr_config.language = LANG_CHINESE;
                        ui_set_language(LANG_CHINESE);
                        break;
                        case 1:
                        usr_config.language = LANG_ENGLISH;
                        ui_set_language(LANG_ENGLISH);
                        break;
                    case 2:
                        usr_config.language = LANG_RUSSIAN;
                        ui_set_language(LANG_RUSSIAN);
                        break;
                    }
                    ui_switch_screen(UI_SCREEN_SETTING_LIST);
            } else {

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

void ui_language_select_list_init(void)
{
    // creat list
    ui_list_create(UI_SCREEN_LANGUAGE, &language_select_list, 2, 2, 160, 128, 
        language_list_items, sizeof(language_list_items) / sizeof(language_list_items[0]),
        &songti_regular_20_font, ui_list_event_language_select);

    if (usr_config.language == LANG_CHINESE) {
        language_select_list.selected_index = 0;
    } else if (usr_config.language == LANG_RUSSIAN) {
        language_select_list.selected_index = 2;
    } else {
        language_select_list.selected_index = 1;
    }
}
