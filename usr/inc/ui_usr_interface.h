#ifndef UI_USR_INTERFACE_H
#define UI_USR_INTERFACE_H

#include <stdint.h>
#include "ui_core.h"
#include "multi_timer.h"

#define USR_CONFIG_ID           100
#define USR_POINT_CALI_ID       101
#define USR_FACTORY_CALI_ID     102

typedef enum {
    counterclockwise = 0,
    clockwise,
} clockwise_direction_t;
typedef enum {
    nm = 0,
    ft_lbs,
    steps_100,
} unit_t;

typedef enum {
    angle_flag,
    limits_flag,
    bolter_flag,
    adjust_lock_flag,
    torsensor_flag,
} setting_item_t;

typedef struct {
    bool angle_enabled;
    bool limits_enabled;
    bool bolter_enabled;
    bool adjust_lock_enabled;
    bool torsensor_enabled;
} settings_flag_t;

typedef struct {
    int CalibrTorque ;
    int gSetTorque ;
} factory_cali_t; 

typedef struct {
    int expect_torque;
    int act_torque[5];
} point_cali_t;

typedef struct {
    uint16_t Torque_value;
    uint16_t angle_value;
    unit_t unit;
    ui_language_t language;
    settings_flag_t settings_flags;
} usr_config_param_t;

typedef struct {
    point_cali_t point_cali[5];
} usr_point_cali_t;

typedef struct {
    uint16_t gSetTorqueAdc[28];
    uint16_t factory_cali_point[28];
} usr_factory_cali_t;

extern usr_config_param_t usr_config;
extern usr_point_cali_t usr_point_cali;
extern usr_factory_cali_t usr_factory_cali;
extern multi_timer_t timer_save_usr_data;

void ui_data_logging_list_init(void);
void ui_extended_list_init(void);
void ui_extended_list_init(void);
void ui_main_list_init(void);
void ui_main_screen_init(void);
void ui_setting_list_init(void);
void ui_wifi_screen_init(void);
void ui_wifi_ap_screen_init(void);
void ui_wifi_status_screen_init(void);
void ui_password_screen_init(void);
void ui_unit_select_list_init(void);
void ui_point_cali_list_init(void);
void ui_point_cali_screen_init(void);
void ui_factory_cali_screen_init(void);
void ui_language_select_list_init(void);
void ui_ttm_screen_init(void);

void set_torque_value(int value);
void set_angle_value(int value);
void set_clock_direction(clockwise_direction_t direction);
void set_wifi_status_client_connected(void);
void set_wifi_status_client_disconnected(void);

bool get_setting_flags(setting_item_t item);
int nm_to_lbs_ft(int nm_value);
int lbs_ft_to_nm(int lbs_ft);
unit_t get_unit_selected(void);
unit_t get_last_unit_selected(void);
unit_t set_last_unit_selected(unit_t unit);

void timer_save_callback(multi_timer_t *timer, void *user_data);

void ui_wifi_set_ip(const char *ip_str);
void ui_wifi_ap_scan_begin(void);
void ui_wifi_ap_add_ap(const char *ssid);
void ui_wifi_connect_selected_ap_password(const char *password);
void ui_wifi_status_set_field(const char *field, const char *value);

#endif
