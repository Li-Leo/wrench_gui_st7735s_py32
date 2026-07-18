#include "main.h"


ui_list_t unit_select_list;

// 扭矩(N·m) = 扭矩(lbf·ft) * 1.3558
// 1 lbf·ft = 1.3558 N·m

static language_text_t unit_list_items[] = {
    {"\xe2\x88\x9a\x4e\x6d", "\xe2\x88\x9a\x4e\x6d", "\xe2\x88\x9a\xd0\x9d\xd0\xbc"},
    {"\xc3\x97\x66\x74\x2f\x6c\x62\x73", "\xc3\x97\x66\x74\x2f\x6c\x62\x73", "\xc3\x97FT.LBS"},
    {"\xc3\x97\x31\x30\x30\x20\x53\x74\x65\x70\x73", "\xc3\x97\x31\x30\x30\x20\x53\x74\x65\x70\x73", "\xc3\x97\xd0\xa8\xd0\xb0\xd0\xb3\x20\x31\x30\x30"},
    {"Back", "\xe8\xbf\x94\xe5\x9b\x9e", "\xd0\x9d\xd0\xb0\xd0\xb7\xd0\xb0\xd0\xb4"}
};

void ui_list_event_unit_select(ui_control_t *ctrl, ui_event_t event)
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
                if (item_index == 3) {
                    const char* text = ui_text(&unit_list_items[item_index]);
                    lcd_draw_text(ui_resolve_font(list->font), text, ctrl->x + 4, y_offset, txt_color, item_bg_color);
                } else {
                    lcd_draw_text(ui_resolve_font(list->font), ui_text(&unit_list_items[item_index]), ctrl->x + 4, y_offset, txt_color, item_bg_color);
                }
            }
        }
    } else if (event == UI_EVENT_CLICK) {
        if (list->selected_index < list->item_count) {
            // const char *selected_item = list->items[list->selected_index];

            if (list->selected_index < 3) {
                switch (list->selected_index) {
                    case 0:
                        if (usr_config.unit != nm) {
                            usr_config.unit = nm;
                            unit_list_items[0].en = "\xe2\x88\x9a\x4e\x6d";
                            unit_list_items[0].ru = "\xe2\x88\x9a\xd0\x9d\xd0\xbc";
                            unit_list_items[1].en = "\xc3\x97\x66\x74\x2f\x6c\x62\x73";
                            unit_list_items[1].ru = "\xc3\x97FT.LBS";
                            unit_list_items[2].en = "\xc3\x97\x31\x30\x30\x20\x53\x74\x65\x70\x73";
                            unit_list_items[2].ru = "\xc3\x97\xd0\xa8\xd0\xb0\xd0\xb3\x20\x31\x30\x30";
                            ctrl->dirty = UI_DIRTY;
                        }
                        break;
                    case 1:
                        if (usr_config.unit != ft_lbs) {
                            usr_config.unit = ft_lbs;
                            unit_list_items[0].en = "\xc3\x97\x4e\x6d" ;
                            unit_list_items[0].ru = "\xc3\x97\xd0\x9d\xd0\xbc";
                            unit_list_items[1].en = "\xe2\x88\x9a\x66\x74\x2f\x6c\x62\x73";
                            unit_list_items[1].ru = "\xe2\x88\x9aFT.LBS";
                            unit_list_items[2].en = "\xc3\x97\x31\x30\x30\x20\x53\x74\x65\x70\x73";
                            unit_list_items[2].ru = "\xc3\x97\xd0\xa8\xd0\xb0\xd0\xb3\x20\x31\x30\x30";
                            ctrl->dirty = UI_DIRTY;
                        }
                        break;
                    case 2:
                        if (usr_config.unit != steps_100) {
                            usr_config.unit = steps_100;
                            unit_list_items[0].en = "\xc3\x97\x4e\x6d" ;
                            unit_list_items[0].ru = "\xc3\x97\xd0\x9d\xd0\xbc";
                            unit_list_items[1].en = "\xc3\x97\x66\x74\x2f\x6c\x62\x73";
                            unit_list_items[1].ru = "\xc3\x97FT.LBS";
                            unit_list_items[2].en = "\xe2\x88\x9a\x31\x30\x30\x20\x53\x74\x65\x70\x73";
                            unit_list_items[2].ru = "\xe2\x88\x9a\xd0\xa8\xd0\xb0\xd0\xb3\x20\x31\x30\x30";
                            ctrl->dirty = UI_DIRTY;
                        }
                        break;
                }
            } else {
                ui_switch_screen(UI_SCREEN_SETTING_LIST);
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

void ui_unit_select_list_init(void)
{
    if (usr_config.unit == nm) {
        unit_list_items[0].en = "\xe2\x88\x9a\x4e\x6d";
        unit_list_items[0].ru = "\xe2\x88\x9a\xd0\x9d\xd0\xbc";
        unit_list_items[1].en = "\xc3\x97\x66\x74\x2f\x6c\x62\x73";
        unit_list_items[1].ru = "\xc3\x97FT.LBS";
        unit_list_items[2].en = "\xc3\x97\x31\x30\x30\x20\x53\x74\x65\x70\x73";
        unit_list_items[2].ru = "\xc3\x97\xd0\xa8\xd0\xb0\xd0\xb3\x20\x31\x30\x30";
    }

    if (usr_config.unit == ft_lbs) {
        unit_list_items[0].en = "\xc3\x97\x4e\x6d" ;
        unit_list_items[0].ru = "\xc3\x97\xd0\x9d\xd0\xbc";
        unit_list_items[1].en = "\xe2\x88\x9a\x66\x74\x2f\x6c\x62\x73";
        unit_list_items[1].ru = "\xe2\x88\x9aFT.LBS";
        unit_list_items[2].en = "\xc3\x97\x31\x30\x30\x20\x53\x74\x65\x70\x73";
        unit_list_items[2].ru = "\xc3\x97\xd0\xa8\xd0\xb0\xd0\xb3\x20\x31\x30\x30";

    }

    if (usr_config.unit == steps_100) {
        unit_list_items[0].en = "\xc3\x97\x4e\x6d" ;
        unit_list_items[0].ru = "\xc3\x97\xd0\x9d\xd0\xbc";
        unit_list_items[1].en = "\xc3\x97\x66\x74\x2f\x6c\x62\x73";
        unit_list_items[1].ru = "\xc3\x97FT.LBS";
        unit_list_items[2].en = "\xe2\x88\x9a\x31\x30\x30\x20\x53\x74\x65\x70\x73";
        unit_list_items[2].ru = "\xe2\x88\x9a\xd0\xa8\xd0\xb0\xd0\xb3\x20\x31\x30\x30";
    }

    // creat list
    ui_list_create(UI_SCREEN_UNIT_SELECT_LIST, &unit_select_list, 0, 0, 160, 128, unit_list_items, sizeof(unit_list_items) / sizeof(unit_list_items[0]),
        &songti_regular_20_font, ui_list_event_unit_select);
}

unit_t get_unit_selected(void)
{
    return usr_config.unit;
}

int nm_to_lbs_ft(int nm_value)
{
    return (int)(nm_value / 1.35582f);
}

int lbs_ft_to_nm(int lbs_ft)
{
    return (int)(lbs_ft * 1.35582f);
}

