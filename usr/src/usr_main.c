#include "main.h"
#include "sfud.h"

usr_config_param_t usr_config;
usr_point_cali_t usr_point_cali;
usr_factory_cali_t usr_factory_cali;

multi_timer_t timer_tx_dma_uart;
multi_timer_t timer_key_scan;
multi_timer_t timer_save_usr_data;

void gSetTorqueAdcToK(void);

extern uint16_t gSetTorqueAdc[28];
extern uint16_t CalibrTorqueValue[28];
// Default values for user data
static const usr_config_param_t default_usr_config = {
    .Torque_value = gSetNmTorqueMin ,
    .angle_value = 0 ,
    .unit = nm,
    .language = LANG_CHINESE,
    .settings_flags = {false, false, false, false, false}
};
static const usr_point_cali_t default_usr_point_cali = {
    .point_cali = {
        {.expect_torque = 0, .act_torque = {gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin}},
        {.expect_torque = 0, .act_torque = {gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin}},
        {.expect_torque = 0, .act_torque = {gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin}},
        {.expect_torque = 0, .act_torque = {gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin}},
        {.expect_torque = 0, .act_torque = {gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin, gSetNmTorqueMin}}
    }
};
static const usr_factory_cali_t default_usr_factory_cali = {
    .gSetTorqueAdc = {
    2830,
    2969,
    3488,
    4007,
    4526,
    5045,
    5564,
    6083,
    6602,
    7121,
    7640,
    8159,
    8678,
    9197,
    9716,
    10235,
    10754,
    11273,
    11792,
    12311,
    12830,
    13349,
    13868,
    14387,
    14906,
    15425,
    15944,
    11900  },
    .factory_cali_point = { 
    1460,
    1652,
    1904,
    2155,
    2407,
    2659,
    2911,
    3163,
    3414,
    3666,
    3918,
    4170,
    4422,
    4673,
    4925,
    5177,
    5429,
    5681,
    5932,
    6184,
    6436,
    6688,
    6940,
    7191,
    7443,
    7695,
    7947,
    8200 }
};

void load_or_init_usr_config(void)
{
    uint16_t read_size;
    wl_status_t status = wl_read(USR_CONFIG_ID, (uint8_t*)&usr_config, &read_size, sizeof(usr_config_param_t));
    if (status != wl_ok || read_size != sizeof(usr_config_param_t)) {
        usr_config = default_usr_config;
    }
    if (usr_config.language >= LANG_COUNT) {
        usr_config.language = LANG_CHINESE;
    }
    ui_set_language(usr_config.language);
}
void load_or_init_usr_point_cali(void)
{
    uint16_t read_size;
    wl_status_t status = wl_read(USR_POINT_CALI_ID, (uint8_t*)&usr_point_cali, &read_size, sizeof(usr_point_cali_t));
    if (status != wl_ok || read_size != sizeof(usr_point_cali_t)) {
        usr_point_cali = default_usr_point_cali;
    }
}
void load_or_init_usr_factory_cali(void)
{
    uint16_t read_size;
    wl_status_t status = wl_read(USR_FACTORY_CALI_ID, (uint8_t*)&usr_factory_cali, &read_size, sizeof(usr_factory_cali_t));
    if (status != wl_ok || read_size != sizeof(usr_factory_cali_t)) {
        usr_factory_cali = default_usr_factory_cali;
        multi_timer_start_once(&timer_save_usr_data, 50, timer_save_callback, (void*)USR_FACTORY_CALI_ID);
    }
}
void timer_save_callback(multi_timer_t *timer, void *user_data)
{
    if (user_data == (void*)USR_CONFIG_ID) {
        wl_write(USR_CONFIG_ID, (uint8_t*)&usr_config, sizeof(usr_config_param_t));
    } else if (user_data == (void*)USR_POINT_CALI_ID) {
        wl_write(USR_POINT_CALI_ID, (uint8_t*)&usr_point_cali, sizeof(usr_point_cali_t));
    } else if (user_data == (void*)USR_FACTORY_CALI_ID) {
        wl_write(USR_FACTORY_CALI_ID, (uint8_t*)&usr_factory_cali, sizeof(usr_factory_cali_t));
    }
}
void timer_key_scan_callback(multi_timer_t *timer, void *user_data){
    key_handle_scan();
}
void timer_callback(multi_timer_t *timer, void *user_data){
    static uint16_t color = COLOR_BLUE;
    st7735s_fill_rect(0, 0, 50, 50, color);
    color = (color == COLOR_BLUE) ? COLOR_RED : COLOR_BLUE; // switch color
}
void key_call_back(key_id_t key_id, key_event_t event)
{
    static bool confirm_hold_reported = false;

    if (key_id == KEY_CONFIRM) {
        switch (event) {
        case KEY_EVENT_PRESSED:
            confirm_hold_reported = false;
            break;
        case KEY_EVENT_RELEASED:
            if (!confirm_hold_reported) {
                ui_send_click();
            }
            break;
        case KEY_EVENT_HOLD:
            confirm_hold_reported = true;
            ui_send_key_confirm_hold();
            break;
        default:
            break;
        }
    } else if (key_id == KEY_PLUS) {
        switch (event) {
        case KEY_EVENT_PRESSED:
            ui_send_key_up();
            break;
        case KEY_EVENT_RELEASED:
            ui_send_key_up_release();
            break;
        case KEY_EVENT_HOLD:
            ui_send_key_up_hold();
            break;
        default:
            break;
        }
    } else if (key_id == KEY_MINUS) {
        switch (event) {
        case KEY_EVENT_PRESSED:
            ui_send_key_down();
            break;
        case KEY_EVENT_RELEASED:
            ui_send_key_down_release();
            break;
        case KEY_EVENT_HOLD:
            ui_send_key_down_hold();
            break;
        default:
            break;
        }
    }
}
unsigned short crc16(unsigned char *buf, unsigned int len);
const unsigned short crc16_tab[] = { 0x0000, 0x1021, 0x2042, 0x3063, 0x4084,
		0x50a5, 0x60c6, 0x70e7, 0x8108, 0x9129, 0xa14a, 0xb16b, 0xc18c, 0xd1ad,
		0xe1ce, 0xf1ef, 0x1231, 0x0210, 0x3273, 0x2252, 0x52b5, 0x4294, 0x72f7,
		0x62d6, 0x9339, 0x8318, 0xb37b, 0xa35a, 0xd3bd, 0xc39c, 0xf3ff, 0xe3de,
		0x2462, 0x3443, 0x0420, 0x1401, 0x64e6, 0x74c7, 0x44a4, 0x5485, 0xa56a,
		0xb54b, 0x8528, 0x9509, 0xe5ee, 0xf5cf, 0xc5ac, 0xd58d, 0x3653, 0x2672,
		0x1611, 0x0630, 0x76d7, 0x66f6, 0x5695, 0x46b4, 0xb75b, 0xa77a, 0x9719,
		0x8738, 0xf7df, 0xe7fe, 0xd79d, 0xc7bc, 0x48c4, 0x58e5, 0x6886, 0x78a7,
		0x0840, 0x1861, 0x2802, 0x3823, 0xc9cc, 0xd9ed, 0xe98e, 0xf9af, 0x8948,
		0x9969, 0xa90a, 0xb92b, 0x5af5, 0x4ad4, 0x7ab7, 0x6a96, 0x1a71, 0x0a50,
		0x3a33, 0x2a12, 0xdbfd, 0xcbdc, 0xfbbf, 0xeb9e, 0x9b79, 0x8b58, 0xbb3b,
		0xab1a, 0x6ca6, 0x7c87, 0x4ce4, 0x5cc5, 0x2c22, 0x3c03, 0x0c60, 0x1c41,
		0xedae, 0xfd8f, 0xcdec, 0xddcd, 0xad2a, 0xbd0b, 0x8d68, 0x9d49, 0x7e97,
		0x6eb6, 0x5ed5, 0x4ef4, 0x3e13, 0x2e32, 0x1e51, 0x0e70, 0xff9f, 0xefbe,
		0xdfdd, 0xcffc, 0xbf1b, 0xaf3a, 0x9f59, 0x8f78, 0x9188, 0x81a9, 0xb1ca,
		0xa1eb, 0xd10c, 0xc12d, 0xf14e, 0xe16f, 0x1080, 0x00a1, 0x30c2, 0x20e3,
		0x5004, 0x4025, 0x7046, 0x6067, 0x83b9, 0x9398, 0xa3fb, 0xb3da, 0xc33d,
		0xd31c, 0xe37f, 0xf35e, 0x02b1, 0x1290, 0x22f3, 0x32d2, 0x4235, 0x5214,
		0x6277, 0x7256, 0xb5ea, 0xa5cb, 0x95a8, 0x8589, 0xf56e, 0xe54f, 0xd52c,
		0xc50d, 0x34e2, 0x24c3, 0x14a0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
		0xa7db, 0xb7fa, 0x8799, 0x97b8, 0xe75f, 0xf77e, 0xc71d, 0xd73c, 0x26d3,
		0x36f2, 0x0691, 0x16b0, 0x6657, 0x7676, 0x4615, 0x5634, 0xd94c, 0xc96d,
		0xf90e, 0xe92f, 0x99c8, 0x89e9, 0xb98a, 0xa9ab, 0x5844, 0x4865, 0x7806,
		0x6827, 0x18c0, 0x08e1, 0x3882, 0x28a3, 0xcb7d, 0xdb5c, 0xeb3f, 0xfb1e,
		0x8bf9, 0x9bd8, 0xabbb, 0xbb9a, 0x4a75, 0x5a54, 0x6a37, 0x7a16, 0x0af1,
		0x1ad0, 0x2ab3, 0x3a92, 0xfd2e, 0xed0f, 0xdd6c, 0xcd4d, 0xbdaa, 0xad8b,
		0x9de8, 0x8dc9, 0x7c26, 0x6c07, 0x5c64, 0x4c45, 0x3ca2, 0x2c83, 0x1ce0,
		0x0cc1, 0xef1f, 0xff3e, 0xcf5d, 0xdf7c, 0xaf9b, 0xbfba, 0x8fd9, 0x9ff8,
		0x6e17, 0x7e36, 0x4e55, 0x5e74, 0x2e93, 0x3eb2, 0x0ed1, 0x1ef0 };

unsigned short crc16(unsigned char *buf, unsigned int len)
{
	unsigned int i;
	unsigned short cksum = 0;
	for (i = 0; i < len; i++) {
		cksum = crc16_tab[(((cksum >> 8) ^ *buf++) & 0xFF)] ^ (cksum << 8);
	}
	return cksum;
}

uint16_t gTx1SendStep = 0 ;
ui_screen_id_t gPageOld = 0 ;
uint16_t gPageChangeCnt = 10 ;

void SendUart1( void )
{
    uint8_t t_cnt = 0;
    uint8_t tx1Temp[40] ={0,0,0,0,0};
    uint16_t crc16_temp = 0 ;
    uint16_t tx1TemplLen= 0 ;
   
    extern uint16_t gSetTorqueAdc[28];
    extern uint16_t CalibrTorqueValue[28];
    tx1Temp[0]= 0xAA;//??
    tx1Temp[1]= 0x55;
    
    if( gPageOld != current_screen){
        gPageOld = current_screen ;
        gPageChangeCnt = 50 ;
    }
    if( gPageChangeCnt ){
        gPageChangeCnt -- ;
    }
    if(gTx1SendStep == 0 ){       tx1Temp[2]= 0x01;  //gSetTorqueAdc        0--14
        gTx1SendStep ++; tx1TemplLen= 14;
        tx1Temp[3]= tx1TemplLen*2;//ID
        for (t_cnt = 0; t_cnt < tx1TemplLen; t_cnt++) {
            tx1Temp[t_cnt*2 + 4] = (gSetTorqueAdc[t_cnt] >> 8 );  //??
            tx1Temp[t_cnt*2 + 5] = gSetTorqueAdc[t_cnt] ;  //??
        }
        crc16_temp = crc16(&tx1Temp[4],(tx1TemplLen*2));
        tx1Temp[4 + (tx1TemplLen*2)]=crc16_temp>>8;
        tx1Temp[5 + (tx1TemplLen*2)]=crc16_temp;
        if (HAL_UART_Transmit_DMA(&huart1, (uint8_t *)tx1Temp, (tx1TemplLen*2 + 6) ) != HAL_OK) {}
    }
    else if(gTx1SendStep == 1 ){  tx1Temp[2]= 0x02;  //gSetTorqueAdc        15--28
        gTx1SendStep ++; tx1TemplLen= 14;
        tx1Temp[3]= tx1TemplLen*2;//ID
        for (t_cnt = 0; t_cnt < tx1TemplLen; t_cnt++) {
            tx1Temp[t_cnt*2 + 4] = (gSetTorqueAdc[(t_cnt+14)] >> 8 );  //??
            tx1Temp[t_cnt*2 + 5] = gSetTorqueAdc[(t_cnt+14)] ;  //??             //??
        }
        crc16_temp = crc16(&tx1Temp[4],(tx1TemplLen*2));
        tx1Temp[4 + (tx1TemplLen*2)]=crc16_temp>>8;
        tx1Temp[5 + (tx1TemplLen*2)]=crc16_temp;
        if (HAL_UART_Transmit_DMA(&huart1, (uint8_t *)tx1Temp, (tx1TemplLen*2 + 6) ) != HAL_OK) {}
    }
    else if(gTx1SendStep == 2 ){  tx1Temp[2]= 0x03;  //CalibrTorqueValue    0--14
        gTx1SendStep ++; tx1TemplLen= 14;
        tx1Temp[3]= tx1TemplLen*2;//ID
        for (t_cnt = 0; t_cnt < tx1TemplLen; t_cnt++) {
            tx1Temp[t_cnt*2 + 4] = (CalibrTorqueValue[t_cnt] >> 8 );  //??
            tx1Temp[t_cnt*2 + 5] = CalibrTorqueValue[t_cnt] ;  //??
        }
        crc16_temp = crc16(&tx1Temp[4],(tx1TemplLen*2));
        tx1Temp[4 + (tx1TemplLen*2)]=crc16_temp>>8;
        tx1Temp[5 + (tx1TemplLen*2)]=crc16_temp;
        if (HAL_UART_Transmit_DMA(&huart1, (uint8_t *)tx1Temp, (tx1TemplLen*2 + 6) ) != HAL_OK) {}
    }
    else if(gTx1SendStep == 3 ){  tx1Temp[2]= 0x04;  //CalibrTorqueValue    15--28
        gTx1SendStep ++; tx1TemplLen= 14;
        tx1Temp[3]= tx1TemplLen*2;//ID
        for (t_cnt = 0; t_cnt < tx1TemplLen; t_cnt++) {
            tx1Temp[t_cnt*2 + 4] = (CalibrTorqueValue[(t_cnt+14)] >> 8 );  //??
            tx1Temp[t_cnt*2 + 5] = CalibrTorqueValue[(t_cnt+14)] ;  //??             //??
        }
        crc16_temp = crc16(&tx1Temp[4],(tx1TemplLen*2));
        tx1Temp[4 + (tx1TemplLen*2)]=crc16_temp>>8;
        tx1Temp[5 + (tx1TemplLen*2)]=crc16_temp;
        if (HAL_UART_Transmit_DMA(&huart1, (uint8_t *)tx1Temp, (tx1TemplLen*2 + 6) ) != HAL_OK) {}
    } 
    else {                        tx1Temp[2]= 0x05;  //usr_config
        gTx1SendStep ++;
        t_cnt = 0;
        tx1Temp[t_cnt + 4] = (usr_config.Torque_value >> 8 );   t_cnt++; //??
        tx1Temp[t_cnt + 4] = usr_config.Torque_value ;          t_cnt++; //??
        tx1Temp[t_cnt + 4] = (usr_config.angle_value >> 8 );    t_cnt++; //??
        tx1Temp[t_cnt + 4] = usr_config.angle_value ;           t_cnt++; //??
        tx1Temp[t_cnt + 4] = ((uint16_t)GJIANSUBI >> 8 );       t_cnt++; //??
        tx1Temp[t_cnt + 4] = (uint16_t)GJIANSUBI ;              t_cnt++; //??
        tx1Temp[t_cnt + 4] = current_screen ;                   t_cnt++; //
        tx1Temp[t_cnt + 4] = 0 ;
        if(usr_config.settings_flags.angle_enabled){
            tx1Temp[t_cnt + 4] |= 1;
        }
        if(usr_config.settings_flags.limits_enabled){
            tx1Temp[t_cnt + 4] |= 1<<1;
        }
        if(usr_config.settings_flags.bolter_enabled){
            tx1Temp[t_cnt + 4] |= 1<<2;
        }
        if(usr_config.settings_flags.adjust_lock_enabled){
            tx1Temp[t_cnt + 4] |= 1<<3;
        }
        if(usr_config.settings_flags.torsensor_enabled){
            tx1Temp[t_cnt + 4] |= 1<<4;
        }
        t_cnt++; //??
        tx1Temp[3]= t_cnt;//ID
        crc16_temp = crc16(&tx1Temp[4], tx1Temp[3] );
        tx1Temp[4 + tx1Temp[3]]=crc16_temp>>8;
        tx1Temp[5 + tx1Temp[3]]=crc16_temp;
        if (HAL_UART_Transmit_DMA(&huart1, (uint8_t *)tx1Temp, (t_cnt + 6) ) != HAL_OK) {}
    }
    if(gPageChangeCnt ){
        if( gTx1SendStep >= 5){
            gTx1SendStep = 0 ;
        }
    }
    else {
        if( gTx1SendStep >= 10){
            gTx1SendStep = 0 ;
        }
    }
}

void dma_uart_tx_timer_callback(multi_timer_t *timer, void *user_data)
{
    //  SendUart1();
    // HAL_UART_Transmit_DMA(&huart3, (uint8_t*)"hello world\r\n", 12);
}

void usr_main(void)
{
    st7735s_init();
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
    st7735s_fill_rect(0, 0, 160, 128, COLOR_BLACK);
    st7735s_display_on();
    // wl_format();
    wl_init();
    sfud_init();
    data_log_init();

    // Load user data or set defaults
    load_or_init_usr_config();
    load_or_init_usr_point_cali();
    load_or_init_usr_factory_cali();

    memcpy(&gSetTorqueAdc, &usr_factory_cali.gSetTorqueAdc,sizeof(usr_factory_cali.gSetTorqueAdc));
    memcpy(&CalibrTorqueValue, &usr_factory_cali.factory_cali_point,sizeof(usr_factory_cali.factory_cali_point));

    multi_timer_install(HAL_GetTick);
    // multi_timer_start_periodic(&timer_tx_dma_uart, 500, dma_uart_tx_timer_callback, NULL);
    // UART3 is temporarily used as a direct debug shell for flash testing.
    // Restore this WiFi init timer when switching UART3 back to the WiFi module.
    multi_timer_start_once(&timer_tx_wifi_init, 500, timer_wifi_init_callback, NULL);

    key_init();
    for (int i = 0; i < KEY_COUNT; i++) {
        for(int j = 0; j < KEY_EVENT_COUNT; j++) {
            key_handle_set_callback((key_id_t)i, (key_event_t)j, key_call_back);
        }
    }
    multi_timer_start_periodic(&timer_key_scan, KEY_SCAN_TIME_MS, timer_key_scan_callback, NULL);
    uart_handle_init();
    ui_setup();

    while(1) {
        multi_timer_yield();
        ui_draw_screen();
        // shell_debug_process(&g_shell);
        shell_process(&g_shell);

        // if( rrrrffffff){
        //     rrrrffffff = 0;
        //     if(HAL_UART_Transmit_DMA(&huart3, (uint8_t*)aRxBuffer3, 12)!= HAL_OK){
        //     }
        //     if(HAL_UART_Transmit_DMA(&huart1, (uint8_t*)aRxBuffer3, 12)!= HAL_OK){
        //     }
        // }
    }
}

