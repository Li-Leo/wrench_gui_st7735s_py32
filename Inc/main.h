/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "py32f4xx_hal.h"
#include "dma.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"
#include "usr_main.h"
#include "st7735s.h"
#include "multi_timer.h"
#include "key_handle.h"
#include "font_data.h"
#include "ui_core.h"
#include "string.h"
#include "flash_wear_leveling.h"
#include "ui_usr_interface.h"
#include "stdbool.h"
#include "uart_handle.h"
#include <stdint.h>
#include "main.h"
#include "stdlib.h"
#include "core_cm4.h"
#include "param.h"
#include "wifi.h"
#include "data_log.h"

extern multi_timer_t timer_tx_dma_uart;
extern UART_HandleTypeDef UartHandle;

#define LCD_WR_Pin GPIO_PIN_13
#define LCD_WR_GPIO_Port GPIOC
#define LCD_RD_Pin GPIO_PIN_14
#define LCD_RD_GPIO_Port GPIOC

#define KEY_CONFIRM_Pin         GPIO_PIN_0
#define KEY_CONFIRM_GPIO_Port   GPIOB
#define KEY_UP_Pin              GPIO_PIN_1
#define KEY_UP_GPIO_Port        GPIOB
#define KEY_DOWN_Pin            GPIO_PIN_2
#define KEY_DOWN_GPIO_Port      GPIOB
#define LCD_BACKLIGHT_Pin GPIO_PIN_8
#define LCD_BACKLIGHT_GPIO_Port GPIOA
#define LCD_RST_Pin GPIO_PIN_11
#define LCD_RST_GPIO_Port GPIOA
#define LCD_DC_Pin GPIO_PIN_12
#define LCD_DC_GPIO_Port GPIOA
#define LCD_CS_Pin GPIO_PIN_15
#define LCD_CS_GPIO_Port GPIOA

#define KEY_HOLD_INTERVAL_TIME_MS  120
#define KEY_HOLD_FAST_THRESHOLD_MS 2000

/* Exported functions prototypes ---------------------------------------------*/

#define gSetNmTorqueMax 8000
#define gSetNmTorqueMin 1500

#define gCalibrNmTorqueMax 8500
#define gCalibrNmTorqueMin 1200

#define gCalibrNmAdcMax 85000
#define gCalibrNmAdcMin 1200

#define GJIANSUBI 100

#define ANGLE_MAX  360
#define MODEL_TEXT  "40"


void APP_ErrorHandler(void);
extern uint8_t aRxBuffer1[14] ;
extern uint8_t aRxBuffer3[14] ;
extern int rrrrffffff ;

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */


