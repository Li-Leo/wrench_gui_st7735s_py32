#ifndef __ST7735S_DRIVER_H
#define __ST7735S_DRIVER_H

#include <stdint.h>
#include "st7735s_color.h"
#include "font_data.h"

#define ST7735S_MADCTL_MY  0x80  // Row Address Order
#define ST7735S_MADCTL_MX  0x40  // Column Address Order
#define ST7735S_MADCTL_MV  0x20  // Row / Column Exchange
#define ST7735S_MADCTL_ML  0x10  // Vertical Refresh Order
#define ST7735S_MADCTL_RGB 0x00  // RGB Color Filter Panel
#define ST7735S_MADCTL_BGR 0x08  // BGR Color Filter Panel


// 横屏显示，左起横向显示
#define ST7735S_ROTATION_HORIZONTAL_RGB (ST7735S_MADCTL_MV | ST7735S_MADCTL_MY | ST7735S_MADCTL_ML | ST7735S_MADCTL_RGB)

#define ST7735S_ROTATION_HORIZONTAL_RGB11 (ST7735S_MADCTL_MV | ST7735S_MADCTL_MX | ST7735S_MADCTL_RGB)
#define ST7735S_ROTATION_HORIZONTAL_RGB12 (ST7735S_MADCTL_MY | ST7735S_MADCTL_MX | ST7735S_MADCTL_RGB)

#define LCD_WIDTH      160
#define LCD_HEIGHT     128

typedef enum {
    LCD_ORIENTATION_VERTICAL = 0,
    LCD_ORIENTATION_HORIZONTAL = 1
} lcd_orientation_t;

void st7735s_write_command(uint8_t cmd);
void st7735s_write_data(uint8_t data);
void st7735s_reset(void);
void st7735s_set_orientation(lcd_orientation_t orientation);
void st7735s_init(void);
void st7735s_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void st7735s_fill_color(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void st7735s_display_image(uint16_t x0, uint16_t y0, uint16_t width, uint16_t height, const uint16_t *image);
void st7735s_display_off(void);
void st7735s_display_on(void);
void st7735s_fill_rect(uint16_t x_start, uint16_t y_start, uint16_t width, uint16_t height, uint16_t color);
void st7735s_draw_pixel(uint16_t x, uint16_t y, uint16_t color);


void lcd_draw_text(font_t *font, const char *str, uint16_t x, uint16_t y, 
    uint16_t fg_color, uint16_t bg_color);
    
void lcd_fill_rect(uint16_t x_start, uint16_t y_start, uint16_t width, uint16_t height, uint16_t color);
void lcd_draw_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
void lcd_draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);

#endif
