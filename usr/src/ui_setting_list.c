#include "main.h"


ui_list_t setting_list;
// settings_flag_t settings_flags = {0};

static language_text_t setting_list_items[] = {
    {"\xc3\x97\x41\x6e\x67\x6c\x65", "\xc3\x97\xe8\xa7\x92\xe5\xba\xa6"},     // ×Angle
    {"\xc3\x97\x4c\x69\x6d\x69\x74\x73", "\xc3\x97\xe9\x99\x90\xe5\x88\xb6"}, // ×Limits
    {"\xc3\x97\x42\x6f\x6c\x74\x65\x72", "\xc3\x97\xe8\x9e\xba\xe6\xa0\x93"}, // ×Bolter
    {"\xc3\x97\x41\x64\x6a\x75\x73\x74\x20\x4c\x6f\x63\x6b", "\xc3\x97\xe8\xb0\x83\xe6\x95\xb4\xe9\x94\x81\xe5\xae\x9a"}, // "×Adjust Lock"
    {"\xc3\x97\x54\x6f\x72\x73\x65\x6e\x73\x6f\x72", "\xc3\x97\xe6\x89\xad\xe7\x9f\xa9\xe4\xbc\xa0\xe6\x84\x9f\xe5\x99\xa8"}, // "×Torquesensor"
    {"Point Calibr.", "\xe7\x82\xb9\xe6\xa0\xa1\xe5\x87\x86"},
    {"Select Unit", "\xe5\x8d\x95\xe4\xbd\x8d"},
    {"Language", "\xe8\xaf\xad\xe8\xa8\x80"},
    {"Factory Calibr.", "\xe5\xb7\xa5\xe5\x8e\x82\xe6\xa0\xa1\xe5\x87\x86"},
    {"WiFi", "WiFi"},
    {"IP", "IP"},
    {"TCP", "TCP"},
    {"TTM", "\xe9\x80\x8f\xe4\xbc\xa0"},// Transparent Transmission Mode
    {"Back", "\xe8\xbf\x94\xe5\x9b\x9e"}
};

void setting_list_items_init(void)
{
    if (ui_current_language() == LANG_ENGLISH) {
        setting_list_items[0].en = 
            usr_config.settings_flags.angle_enabled ? "\xe2\x88\x9a\x41\x6e\x67\x6c\x65" : "\xc3\x97\x41\x6e\x67\x6c\x65";
    } else {
        setting_list_items[0].cn = 
            usr_config.settings_flags.angle_enabled ? "\xe2\x88\x9a\xe8\xa7\x92\xe5\xba\xa6" : "\xc3\x97\xe8\xa7\x92\xe5\xba\xa6";
    }

    if (ui_current_language() == LANG_ENGLISH) {
        setting_list_items[1].en = 
            usr_config.settings_flags.limits_enabled ? "\xe2\x88\x9a\x4c\x69\x6d\x69\x74\x73" : "\xc3\x97\x4c\x69\x6d\x69\x74\x73";
    } else {
        setting_list_items[1].cn = 
            usr_config.settings_flags.limits_enabled ? "\xe2\x88\x9a\xe9\x99\x90\xe5\x88\xb6" : "\xc3\x97\xe9\x99\x90\xe5\x88\xb6";
    }

    if (ui_current_language() == LANG_ENGLISH) {
        setting_list_items[2].en = 
            usr_config.settings_flags.bolter_enabled ? "\xe2\x88\x9a\x42\x6f\x6c\x74\x65\x72" : "\xc3\x97\x42\x6f\x6c\x74\x65\x72";
    } else {
        setting_list_items[2].cn = 
            usr_config.settings_flags.bolter_enabled ? "\xe2\x88\x9a\xe8\x9e\xba\xe6\xa0\x93" : "\xc3\x97\xe8\x9e\xba\xe6\xa0\x93";
    }

    if (ui_current_language() == LANG_ENGLISH) {
        setting_list_items[3].en = 
            usr_config.settings_flags.adjust_lock_enabled ? "\xe2\x88\x9a\x41\x64\x6a\x75\x73\x74\x20\x4c\x6f\x63\x6b" : "\xc3\x97\x41\x64\x6a\x75\x73\x74\x20\x4c\x6f\x63\x6b";
    } else {
        setting_list_items[3].cn = 
            usr_config.settings_flags.adjust_lock_enabled ? "\xe2\x88\x9a\xe8\xb0\x83\xe6\x95\xb4\xe9\x94\x81\xe5\xae\x9a" : "\xc3\x97\xe8\xb0\x83\xe6\x95\xb4\xe9\x94\x81\xe5\xae\x9a";
    }
    
    if (ui_current_language() == LANG_ENGLISH) {
        setting_list_items[4].en = 
            usr_config.settings_flags.torsensor_enabled ? "\xe2\x88\x9a\x54\x6f\x72\x73\x65\x6e\x73\x6f\x72" : "\xc3\x97\x54\x6f\x72\x73\x65\x6e\x73\x6f\x72";
    } else {
        setting_list_items[4].cn = 
            usr_config.settings_flags.torsensor_enabled ? "\xe2\x88\x9a\xe6\x89\xad\xe7\x9f\xa9\xe4\xbc\xa0\xe6\x84\x9f\xe5\x99\xa8"
                        : "\xc3\x97\xe6\x89\xad\xe7\x9f\xa9\xe4\xbc\xa0\xe6\x84\x9f\xe5\x99\xa8";
    }
}

void ui_list_event_setting_list(ui_control_t *ctrl, ui_event_t event)
{
    ui_list_t *list = (ui_list_t *)ctrl;
    uint8_t visible_items = ctrl->height / list->item_height;

    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ? 
                          ctrl->focus_bg_color : ctrl->bg_color;
        // lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);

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
            //     lcd_draw_text(list->font, list->items[item_index], ctrl->x + 4, y_offset, txt_color, item_bg_color);
            // }
            setting_list_items_init();
            if (list->font) {
                const char* text = (ui_current_language() == LANG_CHINESE) ? 
                                  setting_list_items[item_index].cn : 
                                  setting_list_items[item_index].en;
                lcd_draw_text(list->font, text, ctrl->x + 4, y_offset, txt_color, item_bg_color);
            }
        }
    } else if (event == UI_EVENT_CLICK) {
        if (list->selected_index < list->item_count) {
            const char *selected_item = list->items[list->selected_index].en;

            if (list->selected_index < 5) {
                bool *flag = &usr_config.settings_flags.angle_enabled;
                switch (list->selected_index) {
                    case 0: flag = &usr_config.settings_flags.angle_enabled; break;
                    case 1: flag = &usr_config.settings_flags.limits_enabled; break;
                    case 2: flag = &usr_config.settings_flags.bolter_enabled; break;
                    case 3: flag = &usr_config.settings_flags.adjust_lock_enabled; break;
                    case 4: flag = &usr_config.settings_flags.torsensor_enabled; break;
                }
                
                bool new_state = !(*flag);
                *flag = new_state;

                switch (list->selected_index) {
                    case 0:
                        if (ui_current_language() == LANG_ENGLISH) {
                            setting_list_items[0].en = 
                                new_state ? "\xe2\x88\x9a\x41\x6e\x67\x6c\x65" : "\xc3\x97\x41\x6e\x67\x6c\x65";
                        } else {
                            setting_list_items[0].cn = 
                                new_state ? "\xe2\x88\x9a\xe8\xa7\x92\xe5\xba\xa6" : "\xc3\x97\xe8\xa7\x92\xe5\xba\xa6";
                        }
                        break;
                    case 1:
                        if (ui_current_language() == LANG_ENGLISH) {
                            setting_list_items[1].en = 
                                new_state ? "\xe2\x88\x9a\x4c\x69\x6d\x69\x74\x73" : "\xc3\x97\x4c\x69\x6d\x69\x74\x73";
                        } else {
                            setting_list_items[1].cn = 
                                new_state ? "\xe2\x88\x9a\xe9\x99\x90\xe5\x88\xb6" : "\xc3\x97\xe9\x99\x90\xe5\x88\xb6";
                        }
                        break;
                    case 2:
                        if (ui_current_language() == LANG_ENGLISH) {
                            setting_list_items[2].en = 
                                new_state ? "\xe2\x88\x9a\x42\x6f\x6c\x74\x65\x72" : "\xc3\x97\x42\x6f\x6c\x74\x65\x72";
                        } else {
                            setting_list_items[2].cn = 
                                new_state ? "\xe2\x88\x9a\xe8\x9e\xba\xe6\xa0\x93" : "\xc3\x97\xe8\x9e\xba\xe6\xa0\x93";
                        }
                        break;
                    case 3:
                        if (ui_current_language() == LANG_ENGLISH) {
                            setting_list_items[3].en = 
                                new_state ? "\xe2\x88\x9a\x41\x64\x6a\x75\x73\x74\x20\x4c\x6f\x63\x6b" : "\xc3\x97\x41\x64\x6a\x75\x73\x74\x20\x4c\x6f\x63\x6b";
                        } else {
                            setting_list_items[3].cn = 
                                new_state ? "\xe2\x88\x9a\xe8\xb0\x83\xe6\x95\xb4\xe9\x94\x81\xe5\xae\x9a" : "\xc3\x97\xe8\xb0\x83\xe6\x95\xb4\xe9\x94\x81\xe5\xae\x9a";
                        }
                        break;
                    case 4:
                        if (ui_current_language() == LANG_ENGLISH) {
                            setting_list_items[4].en = 
                                new_state ? "\xe2\x88\x9a\x54\x6f\x72\x73\x65\x6e\x73\x6f\x72" : "\xc3\x97\x54\x6f\x72\x73\x65\x6e\x73\x6f\x72";
                        } else {
                            setting_list_items[4].cn = 
                                new_state ? "\xe2\x88\x9a\xe6\x89\xad\xe7\x9f\xa9\xe4\xbc\xa0\xe6\x84\x9f\xe5\x99\xa8"
                                            : "\xc3\x97\xe6\x89\xad\xe7\x9f\xa9\xe4\xbc\xa0\xe6\x84\x9f\xe5\x99\xa8";
                        }
                        break;
                }
                ctrl->dirty = UI_DIRTY;
            } else if (strcmp(selected_item, "Point Calibr.") == 0) {
                ui_switch_screen(UI_SCREEN_POINT_CALI_LIST);
            } else if (strcmp(selected_item, "Select Unit") == 0) {
                ui_switch_screen(UI_SCREEN_UNIT_SELECT_LIST);
            } else if (strcmp(selected_item, "Language") == 0) {
                ui_switch_screen(UI_SCREEN_LANGUAGE);
            } else if (strcmp(selected_item, "Factory Calibr.") == 0) {
                // ui_switch_screen(UI_SCREEN_FACTORY_CALI);
                ui_switch_screen_with_param(UI_SCREEN_PASSWORD, (void*)UI_SCREEN_FACTORY_CALI);
            } else if (strcmp(selected_item, "WiFi") == 0) {
                ui_switch_screen(UI_SCREEN_WIFI_AP);
            } else if (strcmp(selected_item, "IP") == 0) {
                ui_switch_screen(UI_SCREEN_WIFI_STATUS);
            } else if (strcmp(selected_item, "TCP") == 0) {
                ui_switch_screen(UI_SCREEN_WIFI);
            } else if (strcmp(selected_item, "TTM") == 0) {
                ui_switch_screen(UI_SCREEN_TTM);
            } else if (strcmp(selected_item, "Back") == 0) {
                ui_switch_screen(UI_SCREEN_EXTENDED);
                multi_timer_start_once(&timer_save_usr_data, 50, timer_save_callback, (void*)USR_CONFIG_ID);
            }
        }
    } else if (event == UI_EVENT_KEY_UP) {
        if (list->selected_index > 0) {
            if (list->selected_index > list->first_visible_index) {
                list->selected_index--;
            } else if (list->first_visible_index > 0) {
                list->first_visible_index -= visible_items;
                list->selected_index = list->first_visible_index + visible_items - 1;

                lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, ctrl->bg_color);
            }
            ctrl->dirty = UI_DIRTY;
        }
    } else if (event == UI_EVENT_KEY_DOWN) {
        if (list->selected_index < list->item_count - 1) {
            if (list->selected_index < list->first_visible_index + visible_items - 1) {
                list->selected_index++;
            } else if (list->first_visible_index + visible_items < list->item_count) {
                list->first_visible_index += visible_items;
                list->selected_index = list->first_visible_index;

                lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, ctrl->bg_color);
            }
            ctrl->dirty = UI_DIRTY;
        }
    }
    
    // if (event == UI_EVENT_KEY_UP || event == UI_EVENT_KEY_DOWN) {
    //     list_scrollbar.max_value = (list->item_count > visible_items) ? 
    //                              (list->item_count - visible_items) : 0;
    //     list_scrollbar.current_value = list->first_visible_index;
    //     list_scrollbar.base.dirty = UI_DIRTY;
    // }
}

void ui_setting_list_init(void)
{
    setting_list_items_init();
    // creat list
    ui_list_create(UI_SCREEN_SETTING_LIST, &setting_list, 0, 0, 160 - 6, 128, setting_list_items, sizeof(setting_list_items) / sizeof(setting_list_items[0]),
                   &songti_regular_20_font, ui_list_event_setting_list);

    // set list style
    // ui_set_text_color(&setting_list.base, COLOR_WHITE);
    // ui_set_focus_color(&setting_list.base, COLOR_RED);
    // ui_set_bg_color(&setting_list.base, COLOR_BLACK);
    // ui_set_focus_bg_color(&setting_list.base, COLOR_BLACK);

    // ui_scrollbar_create(UI_SCREEN_SETTING_LIST, &list_scrollbar, 
    //                     setting_list.base.x + setting_list.base.width, 
    //                     setting_list.base.y, 
    //                     4, 
    //                     setting_list.base.height, setting_list.base.height / setting_list.item_height,
    //                     sizeof(setting_list_items)/sizeof(*setting_list_items),
    //                     setting_list.item_height,
    //                     4);
    // ui_set_bg_color(&list_scrollbar.base, COLOR_GRAY);
    // list_scrollbar.slider_color = COLOR_RED;
}

bool get_setting_flags(setting_item_t item)
{
    switch (item) {
        case angle_flag:
            return usr_config.settings_flags.angle_enabled;
        case limits_flag:
            return usr_config.settings_flags.limits_enabled;
        case bolter_flag:
            return usr_config.settings_flags.bolter_enabled;
        case adjust_lock_flag:
            return usr_config.settings_flags.adjust_lock_enabled;
        case torsensor_flag:
            return usr_config.settings_flags.torsensor_enabled;
        default:
            return false;
    }
}
