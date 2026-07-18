#include "main.h"

typedef enum {
    kHmiStart,
    kHmiRun,
    kHmiRunEdit,
    kHmiSetTorque,
    kHmiExtended,           //��չ�˵��������
    kHmiExtendedEnable,     //��չ�˵���������
    kHmiSetting,            //�����б�
    kHmiSettingOne,         //�����б�
    kHmiSettingTwo,         //�����б�
    kHmiSetUnit,            //���õ�λ
    kHmiSetLanguage,        //��������
    kHmiSetPointCalibrList,
    kHmiSetPointCalibr1,
    kHmiSetPointCalibr2,
    kHmiSetPointCalibr3,
    kHmiSetPointCalibr4,
    kHmiSetPointCalibrMax,
    
    kHmiFctCalibr1,
    kHmiFctCalibr2,
    kHmiFctCalibr3,
    kHmiFctCalibr4,
    kHmiFctCalibr5,
    kHmiFctCalibr6,
    kHmiFctCalibr7,
    kHmiFctCalibr8,
    kHmiFctCalibr9,
    kHmiFctCalibr10,
    kHmiFctCalibr11,
    kHmiFctCalibr12,
    kHmiFctCalibr13,
    kHmiFctCalibr14,
    kHmiFctCalibr15,
    kHmiFctCalibr16,
    kHmiFctCalibr17,
    kHmiFctCalibr18,
    kHmiFctCalibr19,
    kHmiFctCalibr20,
    kHmiFctCalibr21,
    kHmiFctCalibr22,
    kHmiFctCalibr23,
    kHmiFctCalibr24,
    kHmiFctCalibr25,
    kHmiFctCalibr26,
    kHmiFctCalibr27,
    kHmiFctCalibrMax,
    kHmiPassWord,
    kHmiSetJiaoDu,
    kHmiSetUserDate,
    kHmiSetUserDateSure,
} kHMIStatus;


factory_cali_t factory_cali_offset_min;
factory_cali_t factory_cali_offset_max;
uint16_t CalibrTorqueValue[28];
uint16_t gSetTorqueAdc[28];
volatile uint16_t gTorqueAdcMax = 18000 ;
extern multi_timer_t timer_key_hold; 
int act_torque_value_factory = 0;
int expect_torque_value_factory = 0;
uint8_t select_state_factory = 0;
uint32_t key_hold_start_time_factory = 0;

uint8_t current_cali_page = 0;

ui_label_t act_torque_factory, expect_torque_factory;
ui_label_t title_point_cali_factory, title_act_torque_factory;
ui_label_t unit_cali_factory, unit_cali1_factory, title_factory_cali;

ui_shape_t line_upper_cali_factory;
ui_shape_t line_lower_cali_factory;

void gSetTorqueAdcToK(void);

void timer_key_up_hold_callback_cali_factory(multi_timer_t *timer, void *user_data)
{
    uint32_t current_time = HAL_GetTick();
    uint32_t hold_duration = current_time - key_hold_start_time_factory;
    int step = (hold_duration > KEY_HOLD_FAST_THRESHOLD_MS) ? 100 : 10;
    
    if (current_cali_page <= 1) {
        if (select_state_factory > 0) {
            if (act_torque_value_factory + step <= gCalibrNmTorqueMax ) {
                act_torque_value_factory += step;
                act_torque_factory.base.dirty = UI_DIRTY;
            } else {
                act_torque_value_factory = gCalibrNmTorqueMax;
                act_torque_factory.base.dirty = UI_DIRTY;
            }
        } else {
            if (expect_torque_value_factory + step <= gCalibrNmAdcMax) {
                expect_torque_value_factory += step;
                expect_torque_factory.base.dirty = UI_DIRTY;
            } else {
                expect_torque_value_factory = gCalibrNmAdcMax;
                expect_torque_factory.base.dirty = UI_DIRTY;
            }
            if (expect_torque_value_factory < gCalibrNmTorqueMin) {
                expect_torque_value_factory = gCalibrNmTorqueMin;
                expect_torque_factory.base.dirty = UI_DIRTY;
            }
        }
    } else {
        if (select_state_factory) {
            if (expect_torque_value_factory + step <= gCalibrNmTorqueMax) {
                expect_torque_value_factory += step;
                expect_torque_factory.base.dirty = UI_DIRTY;
            } else {
                expect_torque_value_factory = gCalibrNmTorqueMax;
                expect_torque_factory.base.dirty = UI_DIRTY;
            }
            if (expect_torque_value_factory < gCalibrNmTorqueMin) {
                expect_torque_value_factory = gCalibrNmTorqueMin;
                expect_torque_factory.base.dirty = UI_DIRTY;
            }
        }
    }
}
void timer_key_down_hold_callback_cali_factory(multi_timer_t *timer, void *user_data)
{
    uint32_t current_time = HAL_GetTick();
    uint32_t hold_duration = current_time - key_hold_start_time_factory;
    int step = (hold_duration > KEY_HOLD_FAST_THRESHOLD_MS) ? 100 : 10;
    
    if (current_cali_page <= 1) {
        if (select_state_factory > 0) {
            if (act_torque_value_factory - step >= gCalibrNmTorqueMin ) {
                act_torque_value_factory -= step;
                act_torque_factory.base.dirty = UI_DIRTY;
            } else {
                act_torque_value_factory = gCalibrNmTorqueMin;
                act_torque_factory.base.dirty = UI_DIRTY;
            }
        } else {
            if (expect_torque_value_factory - step >= gCalibrNmAdcMin) {
                expect_torque_value_factory -= step;
                expect_torque_factory.base.dirty = UI_DIRTY;
            } else {
                expect_torque_value_factory = gCalibrNmTorqueMin;
                expect_torque_factory.base.dirty = UI_DIRTY;
            }
        }
    } else {
        if (select_state_factory) {
            if (expect_torque_value_factory - step >= gCalibrNmTorqueMin) {
                expect_torque_value_factory -= step;
                expect_torque_factory.base.dirty = UI_DIRTY;
            } else {
                expect_torque_value_factory = gCalibrNmTorqueMin;
                expect_torque_factory.base.dirty = UI_DIRTY;
            }
        }
    }
}

void ui_label_event_factory(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;

    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_text_color : ctrl->text_color;
        
        // lcd_fill_rect(ctrl->x, ctrl->y, ctrl->width, ctrl->height, bg_color);

        if (ctrl == &title_point_cali_factory.base) {
            if (current_cali_page == 0) {
                ui_label_set_text(&title_point_cali_factory, "Offset Min");
            } else if (current_cali_page == 1) {
                ui_label_set_text(&title_point_cali_factory, "Offset Max");
            } else {
                if (ui_current_language() == LANG_CHINESE) {
                    ui_label_set_text(&title_point_cali_factory,"\xe5\xb7\xa5\xe5\x8e\x82\xe6\xa0\xa1\xe5\x87\x86\x20\x20");
                } else {
                    ui_label_set_text(&title_point_cali_factory, (ui_current_language() == LANG_RUSSIAN) ? "\xd0\x97\xd0\xb0\xd0\xb2\xd0\xbe\xd0\xb4\x2e\x20\xd0\xba\xd0\xb0\xd0\xbb\x2e" : "Factory Calibr.");
                }
            }
            if (label->font && label->text) {
                lcd_draw_text(ui_resolve_font(label->font), label->text, ctrl->x, ctrl->y, text_color, bg_color);
            }
        } else if (ctrl == &title_act_torque_factory.base) {
            if (current_cali_page <= 1) {
                if (ui_current_language() == LANG_CHINESE) {
                    ui_label_set_text(&title_act_torque_factory,"\xe5\xae\x9e\xe9\x99\x85\xe6\x89\xad\xe7\x9f\xa9");
                } else {
                    ui_label_set_text(&title_act_torque_factory, (ui_current_language() == LANG_RUSSIAN) ? "\xd0\xa4\xd0\xb0\xd0\xba\xd1\x82\x2e\x20\xd0\xbc\xd0\xbe\xd0\xbc\xd0\xb5\xd0\xbd\xd1\x82" : "Actual Torque");
                }
            } else {
                if (ui_current_language() == LANG_CHINESE) {
                    ui_label_set_text(&title_act_torque_factory,"\xe8\xbf\x90\xe8\xa1\x8c\x20\x20\x20\x20");
                } else {
                    ui_label_set_text(&title_act_torque_factory, (ui_current_language() == LANG_RUSSIAN) ? "\xd0\x97\xd0\xb0\xd0\xbf\xd1\x83\xd1\x81\xd0\xba" "      " : "Running      ");
                }
            }
            if (label->font && label->text) {
                lcd_draw_text(ui_resolve_font(label->font), label->text, ctrl->x, ctrl->y, text_color, bg_color);
            }
        } else if (ctrl == &title_factory_cali.base) {
            char buf[16];
            if (ui_current_language() == LANG_CHINESE) {
                snprintf(buf, sizeof(buf), "\xe6\xa0\xa1\xe5\x87\x86%2d", current_cali_page);
            } else {
                snprintf(buf, sizeof(buf), (ui_current_language() == LANG_RUSSIAN) ? "\xd0\x9a\xd0\xb0\xd0\xbb\xd0\xb8\xd0\xb1\xd1\x80\x2e" "%2d" : "Calibr.%2d", current_cali_page);
            }
            ui_label_set_text(&title_factory_cali, buf);
            lcd_draw_text(ui_resolve_font(label->font), label->text, ctrl->x, ctrl->y, text_color, bg_color);
        }
        
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;
    }
}

void ui_label_event_cali_factory(ui_control_t *ctrl, ui_event_t event)
{
    ui_label_t *label = (ui_label_t *)ctrl;
    
    if (event == UI_EVENT_DRAW) {
        uint16_t bg_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_bg_color : ctrl->bg_color;
        uint16_t text_color = (ui_is_focused_control(ctrl)) ? ctrl->focus_text_color : ctrl->text_color;
        
        if (label->font) {
            char buf[16];
            if (ctrl == &act_torque_factory.base) {
                if (strlen(label->text) == 0) {
                    snprintf(buf, sizeof(buf), "%5d", act_torque_value_factory);
                    lcd_draw_text(ui_resolve_font(label->font), buf, ctrl->x, ctrl->y, text_color, bg_color);
                } else {
                    lcd_draw_text(ui_resolve_font(label->font), label->text, ctrl->x, ctrl->y, text_color, bg_color);
                }
            } else if (ctrl == &expect_torque_factory.base) {
                snprintf(buf, sizeof(buf), "%5d", expect_torque_value_factory);
                lcd_draw_text(ui_resolve_font(label->font), buf, ctrl->x, ctrl->y, text_color, bg_color);
            }
        }
    } else if (event == UI_EVENT_FOCUS) {
        ctrl->dirty = UI_DIRTY;
    } else if (event == UI_EVENT_KEY_UP) {
        if (current_cali_page <= 1) {
            if (select_state_factory > 0) {
                if (act_torque_value_factory + 1 <= gCalibrNmTorqueMax) {
                    act_torque_value_factory += 1;
                    ctrl->dirty = UI_DIRTY;
                } else {
                    act_torque_value_factory = gCalibrNmTorqueMax;
                    ctrl->dirty = UI_DIRTY;
                }
                if (act_torque_value_factory < gCalibrNmTorqueMax ) {
                    act_torque_value_factory = gCalibrNmTorqueMin ;
                    ctrl->dirty = UI_DIRTY;
                }                
                
            } else {
                if (expect_torque_value_factory + 1 <= gCalibrNmAdcMax) {
                    expect_torque_value_factory += 1;
                    ctrl->dirty = UI_DIRTY;
                } else {
                    expect_torque_value_factory = gCalibrNmAdcMax;
                    ctrl->dirty = UI_DIRTY;
                }
                if (expect_torque_value_factory < gCalibrNmAdcMin ) {
                    expect_torque_value_factory = gCalibrNmAdcMin ;
                    ctrl->dirty = UI_DIRTY;
                }
            }
        } else {
            if (select_state_factory) {
                if (expect_torque_value_factory + 1 <= gCalibrNmTorqueMax) {
                    expect_torque_value_factory += 1;
                    ctrl->dirty = UI_DIRTY;
                } else {
                    expect_torque_value_factory = gCalibrNmTorqueMax;
                    ctrl->dirty = UI_DIRTY;
                }
            } else {
                if (current_cali_page < 27) {
                    current_cali_page++;
                    if (get_unit_selected() == ft_lbs) {
                        expect_torque_value_factory = nm_to_lbs_ft(CalibrTorqueValue[current_cali_page - 1]);
                    } else {
                        expect_torque_value_factory = CalibrTorqueValue[current_cali_page - 1];
                    }
                    title_factory_cali.base.dirty = UI_DIRTY;
                }
            }
        }
    } else if (event == UI_EVENT_KEY_DOWN) {
        if (current_cali_page <= 1) {
            if (select_state_factory > 0) {
                if (act_torque_value_factory - 1 >= gCalibrNmTorqueMin) {
                    act_torque_value_factory -= 1;
                    ctrl->dirty = UI_DIRTY;
                } else {
                    act_torque_value_factory = gCalibrNmTorqueMin ;
                    ctrl->dirty = UI_DIRTY;
                }
            } else {
                if (expect_torque_value_factory - 1 >= gCalibrNmAdcMin) {
                    expect_torque_value_factory -= 1;
                    ctrl->dirty = UI_DIRTY;
                } else {
                    expect_torque_value_factory = gCalibrNmAdcMin;
                    ctrl->dirty = UI_DIRTY;
                }
            }
        } else {
            if (select_state_factory) {
                if (expect_torque_value_factory - 1 >= gCalibrNmTorqueMin) {
                    expect_torque_value_factory -= 1;
                    ctrl->dirty = UI_DIRTY;
                } else {
                    expect_torque_value_factory = gCalibrNmTorqueMin;
                    ctrl->dirty = UI_DIRTY;
                }
            } else {
                if (current_cali_page >= 3) {
                    current_cali_page--;
                    if (get_unit_selected() == ft_lbs) {
                        expect_torque_value_factory = nm_to_lbs_ft(CalibrTorqueValue[current_cali_page - 1]);
                    } else {
                        expect_torque_value_factory = CalibrTorqueValue[current_cali_page - 1];
                    }
                    title_factory_cali.base.dirty = UI_DIRTY;
                }
            }
        }
    } else if (event == UI_EVENT_CLICK) {
        if (current_cali_page == 0) {
            if( select_state_factory == 0){
                select_state_factory = 1;
                ui_set_focus_control(&act_torque_factory.base);
            }
            else {
                if (get_unit_selected() == ft_lbs) {
                    CalibrTorqueValue[0] = lbs_ft_to_nm(act_torque_value_factory);
                    gSetTorqueAdc[0] = lbs_ft_to_nm(expect_torque_value_factory);
                } else {
                    CalibrTorqueValue[0] = act_torque_value_factory;
                    gSetTorqueAdc[0] = expect_torque_value_factory;
                }
                if (get_unit_selected() == ft_lbs) {
                    act_torque_value_factory = nm_to_lbs_ft(CalibrTorqueValue[27]);
                    expect_torque_value_factory = nm_to_lbs_ft( gSetTorqueAdc[27]);
                } else {
                    act_torque_value_factory = CalibrTorqueValue[27];
                    expect_torque_value_factory = gSetTorqueAdc[27];
                }
                current_cali_page++;
                select_state_factory = 0;
                title_point_cali_factory.base.dirty = UI_DIRTY;
                title_act_torque_factory.base.dirty = UI_DIRTY;
                ui_set_focus_control(&expect_torque_factory.base);
            }
            act_torque_factory.base.dirty = UI_DIRTY;
            expect_torque_factory.base.dirty = UI_DIRTY;
        } else if (current_cali_page == 1) {
            if (select_state_factory == 0) {
                select_state_factory = 1;
                ui_set_focus_control(&act_torque_factory.base);
            } else {
                if (get_unit_selected() == ft_lbs) {
                    CalibrTorqueValue[27] = lbs_ft_to_nm(act_torque_value_factory);
                    gSetTorqueAdc[27] = lbs_ft_to_nm(expect_torque_value_factory);
                } else {
                    CalibrTorqueValue[27] = act_torque_value_factory;
                    gSetTorqueAdc[27] = expect_torque_value_factory;
                }
                if (get_unit_selected() == ft_lbs) {
                    expect_torque_value_factory = nm_to_lbs_ft(CalibrTorqueValue[1]);
                } else {
                    expect_torque_value_factory = CalibrTorqueValue[1];
                }
                gSetTorqueAdcToK();
                gTorqueAdcMax = gSetTorqueAdc[27] + gSetTorqueAdc[27]*0.05 ;
                select_state_factory = 0;
                current_cali_page++;
                title_point_cali_factory.base.dirty = UI_DIRTY;
                title_act_torque_factory.base.dirty = UI_DIRTY;
                ui_control_show(&title_factory_cali.base);
                ui_control_hide(&act_torque_factory.base);
                ui_control_hide(&unit_cali_factory.base);
                ui_set_focus_control(&expect_torque_factory.base);
                ui_set_focus_color(&expect_torque_factory.base, COLOR_WHITE);
                ui_set_text_color(&title_factory_cali.base, COLOR_YELLOW);
            }
            act_torque_factory.base.dirty = UI_DIRTY;
            expect_torque_factory.base.dirty = UI_DIRTY;
        } else if (current_cali_page <= 27) {
            if (get_unit_selected() == ft_lbs) {
                CalibrTorqueValue[current_cali_page - 1] = lbs_ft_to_nm(expect_torque_value_factory);
            } else {
                CalibrTorqueValue[current_cali_page - 1] = expect_torque_value_factory;
            }
            select_state_factory = (select_state_factory == 1 ? 0 : 1);
            if (select_state_factory == 0) {
                ui_set_focus_color(&expect_torque_factory.base, COLOR_WHITE);
                expect_torque_factory.base.dirty = UI_DIRTY;
                ui_set_text_color(&title_factory_cali.base, COLOR_YELLOW);
            } else {
                ui_set_text_color(&title_factory_cali.base, COLOR_WHITE);
                ui_set_focus_color(&expect_torque_factory.base, COLOR_YELLOW);
                expect_torque_factory.base.dirty = UI_DIRTY;
            }
        }
    } else if (event == UI_EVENT_KEY_CONFIRM_HOLD) {
        for (int i = 0; i < 28; i++) {
            usr_factory_cali.factory_cali_point[i] = CalibrTorqueValue[i];
        }
        multi_timer_start_once(&timer_save_usr_data, 150, timer_save_callback, (void*)USR_FACTORY_CALI_ID);
        current_cali_page = 0;
        select_state_factory = 0;
        ui_set_focus_control(&expect_torque_factory.base);
        ui_set_focus_color(&expect_torque_factory.base, COLOR_YELLOW);
        ui_control_hide(&title_factory_cali.base);
        ui_control_show(&act_torque_factory.base);
        ui_control_show(&unit_cali_factory.base);
        ui_set_text_color(&title_factory_cali.base, COLOR_YELLOW);
        ui_switch_screen(UI_SCREEN_SETTING_LIST);
    } else if (event == UI_EVENT_KEY_UP_HOLD) {
        key_hold_start_time_factory = HAL_GetTick();
        if (select_state_factory >= 1) {
            if (act_torque_value_factory % 10) {
                act_torque_value_factory += 10 - act_torque_value_factory % 10;
            }
        } else {
            if (expect_torque_value_factory % 10) {
                expect_torque_value_factory += 10 - expect_torque_value_factory % 10;
            }
        }
        multi_timer_start_periodic(&timer_key_hold, KEY_HOLD_INTERVAL_TIME_MS, timer_key_up_hold_callback_cali_factory, NULL);
    } else if (event == UI_EVENT_KEY_DOWN_HOLD) {
        key_hold_start_time_factory = HAL_GetTick();
        if (select_state_factory >= 1) {
            if (act_torque_value_factory % 10) {
                act_torque_value_factory -= act_torque_value_factory % 10;
            }
        } else {
            if (expect_torque_value_factory % 10) {
                expect_torque_value_factory -= expect_torque_value_factory % 10;
            }
        }
        multi_timer_start_periodic(&timer_key_hold, KEY_HOLD_INTERVAL_TIME_MS, timer_key_down_hold_callback_cali_factory, NULL);
    } else if (event == UI_EVENT_KEY_UP_RELEASED || event == UI_EVENT_KEY_DOWN_RELEASED) {
        multi_timer_stop(&timer_key_hold);
    }
}

void ui_factory_cali_screen_on_enter(void* param)
{
    act_torque_value_factory = CalibrTorqueValue[0];
    expect_torque_value_factory = gSetTorqueAdc[0];

    if (get_unit_selected() == nm) {
        ui_set_pos(&unit_cali_factory.base, 134, 65);
        ui_label_set_text(&unit_cali_factory, "Nm");
        ui_set_pos(&unit_cali1_factory.base, 134, 104);
        ui_label_set_text(&unit_cali1_factory, " ");        
    } else if (get_unit_selected() == ft_lbs) {
        act_torque_value_factory = nm_to_lbs_ft(act_torque_value_factory);
        expect_torque_value_factory = nm_to_lbs_ft(expect_torque_value_factory);
        ui_set_pos(&unit_cali_factory.base, 100, 65);
        ui_label_set_text(&unit_cali_factory, "ft/lbs");
        ui_set_pos(&unit_cali1_factory.base, 100, 104);
        ui_label_set_text(&unit_cali1_factory, "ft/lbs");
    }    
}

void ui_factory_cali_screen_init(void)
{
    ui_screen_set_events(UI_SCREEN_FACTORY_CALI, ui_factory_cali_screen_on_enter, NULL);
    ui_label_create(UI_SCREEN_FACTORY_CALI, &title_point_cali_factory, 4, 1 + 2, 150, 24, 
    "Point Calibr.", &songti_regular_20_font, ui_label_event_factory);
    if (ui_current_language() == LANG_CHINESE) {
        ui_label_set_text(&title_point_cali_factory,"\xe7\x82\xb9\xe6\xa0\xa1\xe5\x87\x86");
    } else if (ui_current_language() == LANG_RUSSIAN) {
        ui_label_set_text(&title_point_cali_factory, "\xd0\xa2\xd0\xbe\xd1\x87\xd0\xba\xd0\xb0\x20\xd0\xba\xd0\xb0\xd0\xbb\x2e");
    }
        
    // creat line
    ui_line_create(UI_SCREEN_FACTORY_CALI, &line_upper_cali_factory, 0, 27 + 2, 160, 27 + 2, COLOR_WHITE);
    ui_line_create(UI_SCREEN_FACTORY_CALI, &line_lower_cali_factory, 0, 88 + 2, 160, 88 + 2, COLOR_WHITE);
        
    ui_label_create(UI_SCREEN_FACTORY_CALI, &title_act_torque_factory, 4, 32 + 2, 150, 20, 
        "Actual Torque", &songti_regular_20_font, ui_label_event_factory);;
    if (ui_current_language() == LANG_CHINESE) {
        ui_label_set_text(&title_act_torque_factory, "\xe5\xae\x9e\xe9\x99\x85\xe6\x89\xad\xe7\x9f\xa9");
    } else if (ui_current_language() == LANG_RUSSIAN) {
        ui_label_set_text(&title_act_torque_factory, "\xd0\xa4\xd0\xb0\xd0\xba\xd1\x82\x2e\x20\xd0\xbc\xd0\xbe\xd0\xbc\xd0\xb5\xd0\xbd\xd1\x82");
    }

    ui_label_create(UI_SCREEN_FACTORY_CALI, &title_factory_cali, 4, 60, 150, 20, 
        "Calibr.", &songti_regular_20_font, ui_label_event_factory);
    ui_control_hide(&title_factory_cali.base);
    if (ui_current_language() == LANG_CHINESE) {
        ui_label_set_text(&title_factory_cali, "\xe6\xa0\xa1\xe5\x87\x86");
    } else if (ui_current_language() == LANG_RUSSIAN) {
        ui_label_set_text(&title_factory_cali, "\xd0\x9a\xd0\xb0\xd0\xbb\xd0\xb8\xd0\xb1\xd1\x80\x2e");
    }

    ui_label_create(UI_SCREEN_FACTORY_CALI, &act_torque_factory, 16, 54 + 2, 100, 30, 
                    "", &inconsolata_bold_30_font, ui_label_event_cali_factory);
    ui_set_focus_color(&act_torque_factory.base, COLOR_YELLOW);

    ui_label_create(UI_SCREEN_FACTORY_CALI, &unit_cali_factory, 134, 63 + 2, 80, 20, 
                "Nm", &songti_regular_20_font, ui_label_event);

    ui_label_create(UI_SCREEN_FACTORY_CALI, &expect_torque_factory, 16, 93 + 2, 20, 20, 
                    "", &inconsolata_bold_30_font, ui_label_event_cali_factory);
    ui_set_focus_color(&expect_torque_factory.base, COLOR_YELLOW);
    
    ui_label_create(UI_SCREEN_FACTORY_CALI, &unit_cali1_factory, 134, 102 + 2, 20, 20, 
                "Nm", &songti_regular_20_font, ui_label_event);

    ui_set_screen_focus_control(UI_SCREEN_FACTORY_CALI, &expect_torque_factory.base);
}

void set_act_torque_factory_value(int value)
{
    act_torque_value_factory = value;
    act_torque_factory.base.dirty = UI_DIRTY;
}

void set_expect_torque_factory_value(int value)
{
    expect_torque_value_factory = value;
    expect_torque_factory.base.dirty = UI_DIRTY;
}

void gSetTorqueAdcToK(void)
{
    uint32_t tCha;
    uint32_t tAdd;
    uint32_t tCnta ;
	
    tCha = gSetTorqueAdc[kHmiFctCalibrMax - kHmiFctCalibr1] - gSetTorqueAdc[0];
    tAdd = (tCha*10) / ( kHmiFctCalibrMax - kHmiFctCalibr1 ) ;

    for ( tCnta = 1; tCnta < ( kHmiFctCalibrMax - kHmiFctCalibr1 ); tCnta++ ) {
        gSetTorqueAdc[tCnta] = gSetTorqueAdc[ 0 ] + (tAdd*tCnta)/10 ;
    }
}
