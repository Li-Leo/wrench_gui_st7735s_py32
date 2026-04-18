/*
 * ST7735S MCU 8-bit Driver (支持横屏/竖屏切换、区域显示、图片显示)
 * 完全裸机，支持 GPIO 并口驱动
 */

#include <stdint.h>
#include "main.h"
#include "st7735s.h"
#include "font_data.h"
#include "stdlib.h"


// #define LCD_CS_LOW()   HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET)  
// #define LCD_CS_HIGH()  HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET)

// #define LCD_DC_LOW()   HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET)
// #define LCD_DC_HIGH()  HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_SET)

// #define LCD_WR_LOW()   HAL_GPIO_WritePin(LCD_WR_GPIO_Port, LCD_WR_Pin, GPIO_PIN_RESET)
// #define LCD_WR_HIGH()  HAL_GPIO_WritePin(LCD_WR_GPIO_Port, LCD_WR_Pin, GPIO_PIN_SET)

// #define LCD_RST_LOW()  HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_RESET)
// #define LCD_RST_HIGH() HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_SET)


#define LCD_CS_LOW()   GPIOA->BRR  = 1 << 15
#define LCD_CS_HIGH()  GPIOA->BSRR = 1 << 15

#define LCD_DC_LOW()   GPIOA->BRR  = 1 << 12
#define LCD_DC_HIGH()  GPIOA->BSRR = 1 << 12

#define LCD_WR_LOW()   GPIOD->BRR  = 1 << 0
#define LCD_WR_HIGH()  GPIOD->BSRR = 1 << 0

#define LCD_RST_LOW()  GPIOA->BRR  = 1 << 11
#define LCD_RST_HIGH() GPIOA->BSRR = 1 << 11

#define LCD_DATA_PORT  GPIOA

// static lcd_orientation_t lcd_orientation = LCD_ORIENTATION_VERTICAL;

static inline void lcd_write_bus(uint8_t data) {
    LCD_DATA_PORT->ODR = (LCD_DATA_PORT->ODR & 0xFF00) | data;
}

static inline void st7735s_write_command(uint8_t cmd) {
    LCD_CS_LOW();
    LCD_DC_LOW();
    lcd_write_bus(cmd);
    LCD_WR_LOW();
    LCD_WR_HIGH();
    LCD_CS_HIGH();
}

static inline void st7735s_write_data(uint8_t data) {
    LCD_CS_LOW();
    LCD_DC_HIGH();
    lcd_write_bus(data);
    LCD_WR_LOW();
    LCD_WR_HIGH();
    LCD_CS_HIGH();
}

static inline void st7735s_write_color(uint16_t color) {
    LCD_CS_LOW();
    LCD_DC_HIGH();
    
    lcd_write_bus(color >> 8);
    LCD_WR_LOW();
    LCD_WR_HIGH();

    lcd_write_bus(color & 0xFF);
    LCD_WR_LOW();
    LCD_WR_HIGH();

    LCD_CS_HIGH();
}

void st7735s_reset(void) {
    LCD_RST_HIGH();
    HAL_Delay(50);
    LCD_RST_LOW();
    HAL_Delay(200);
    LCD_RST_HIGH();
    HAL_Delay(200);
}

// void st7735s_set_orientation(lcd_orientation_t orientation) {
//     lcd_orientation = orientation;
//     st7735s_write_command(0x36); // Memory Access Control

//     if (orientation == LCD_ORIENTATION_VERTICAL) {
//         st7735s_write_data(0x00 | 0x08); // RGB 竖屏
//     } else {
//         st7735s_write_data(0x20 | 0x00); // RGB 横屏
//     }
// }

void st7735s_init(void) {
    st7735s_reset();

    st7735s_write_command(0x11); // Sleep Out
    HAL_Delay(120);

    //------------------------------------ST7735S Frame Rate-----------------------------------------// 
    st7735s_write_command(0xB1); 
    st7735s_write_data(0x05); 
    st7735s_write_data(0x3C); 
    st7735s_write_data(0x3C); 
    st7735s_write_command(0xB2); 
    st7735s_write_data(0x05); 
    st7735s_write_data(0x3C); 
    st7735s_write_data(0x3C); 
    st7735s_write_command(0xB3); 
    st7735s_write_data(0x05); 
    st7735s_write_data(0x3C); 
    st7735s_write_data(0x3C); 
    st7735s_write_data(0x05); 
    st7735s_write_data(0x3C); 
    st7735s_write_data(0x3C); 
    //------------------------------------End ST7735S Frame Rate---------------------------------// 
    st7735s_write_command(0xB4); //Dot inversion 
    st7735s_write_data(0x03); 
    //------------------------------------ST7735S Power Sequence---------------------------------// 
    st7735s_write_command(0xC0); 
    st7735s_write_data(0x28); 
    st7735s_write_data(0x08); 
    st7735s_write_data(0x04); 
    st7735s_write_command(0xC1); 
    st7735s_write_data(0xC0); 
    st7735s_write_command(0xC2); 
    st7735s_write_data(0x0D); 
    st7735s_write_data(0x00); 
    st7735s_write_command(0xC3); 
    st7735s_write_data(0x8D); 
    st7735s_write_data(0x2A); 
    st7735s_write_command(0xC4); 
    st7735s_write_data(0x8D); 
    st7735s_write_data(0xEE); 
    //---------------------------------End ST7735S Power Sequence-------------------------------------// 
    st7735s_write_command(0xC5); //VCOM 
    st7735s_write_data(0x04); //0x14

    st7735s_write_command(0x36); //MX, MY, RGB mode 
    // st7735s_write_data(0xC0); 
    st7735s_write_data(ST7735S_ROTATION_HORIZONTAL_RGB); 

    //------------------------------------ST7735S Gamma Sequence---------------------------------// 
    st7735s_write_command(0xE0); 
    st7735s_write_data(0x04); 
    st7735s_write_data(0x22); 
    st7735s_write_data(0x07); 
    st7735s_write_data(0x0A); 
    st7735s_write_data(0x2E); 
    st7735s_write_data(0x30); 
    st7735s_write_data(0x25); 
    st7735s_write_data(0x2A); 
    st7735s_write_data(0x28); 
    st7735s_write_data(0x26); 
    st7735s_write_data(0x2E); 
    st7735s_write_data(0x3A); 
    st7735s_write_data(0x00); 
    st7735s_write_data(0x01); 
    st7735s_write_data(0x03); 
    st7735s_write_data(0x13); 
    st7735s_write_command(0xE1); 
    st7735s_write_data(0x04); 
    st7735s_write_data(0x16); 
    st7735s_write_data(0x06); 
    st7735s_write_data(0x0D); 
    st7735s_write_data(0x2D); 
    st7735s_write_data(0x26); 
    st7735s_write_data(0x23); 
    st7735s_write_data(0x27); 
    st7735s_write_data(0x27); 
    st7735s_write_data(0x25); 
    st7735s_write_data(0x2D); 
    st7735s_write_data(0x3B); 
    st7735s_write_data(0x00); 
    st7735s_write_data(0x01); 
    st7735s_write_data(0x04); 
    st7735s_write_data(0x13); 

    //------------------------------------End ST7735S Gamma Sequence-----------------------------// 

    st7735s_write_command(0x3A); //65k mode
    st7735s_write_data(0x05);

    // st7735s_write_command(0x29); //Display on
    st7735s_write_command(0x28); //Display off
    HAL_Delay(50);
    st7735s_write_command(0x2c);
    HAL_Delay(20);

    HAL_GPIO_WritePin(LCD_BACKLIGHT_GPIO_Port, LCD_BACKLIGHT_Pin, GPIO_PIN_SET);

}

void st7735s_draw_pixel(uint16_t x, uint16_t y, uint16_t color)
{
    st7735s_set_window(x, y, x, y);
    st7735s_write_color(color);
}

static inline void st7735s_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    st7735s_write_command(0x2A); // Column Address Set
    st7735s_write_data(x0 >> 8);
    st7735s_write_data(x0 & 0xFF);
    st7735s_write_data(x1 >> 8);
    st7735s_write_data(x1 & 0xFF);

    st7735s_write_command(0x2B); // Row Address Set
    st7735s_write_data(y0 >> 8);
    st7735s_write_data(y0 & 0xFF);
    st7735s_write_data(y1 >> 8);
    st7735s_write_data(y1 & 0xFF);

    st7735s_write_command(0x2C); // Memory Write
}

void st7735s_fill_color(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color) {
    uint32_t total_pixels = (x1 - x0 + 1) * (y1 - y0 + 1);

    st7735s_set_window(x0, y0, x1, y1);

    for (uint32_t i = 0; i < total_pixels; i++) {
        st7735s_write_data(color >> 8);
        st7735s_write_data(color & 0xFF);
    }
}

void st7735s_fill_rect(uint16_t x_start, uint16_t y_start, uint16_t width, uint16_t height, uint16_t color) 
{  							  

    st7735s_set_window(x_start, y_start, x_start + width - 1 , y_start + height - 1 );

    uint32_t total_pixels = width * height;
    
    for (uint32_t i = 0; i < total_pixels; i++) {
        st7735s_write_color(color);
    }
}

void st7735s_fill_rect_ext(uint16_t x_start, uint16_t y_start, uint16_t width, uint16_t height, uint16_t color) 
{  							  

    st7735s_set_window(x_start, y_start, x_start + width - 1 , y_start + height - 1 );

    uint32_t total_pixels = width * height;

    LCD_CS_LOW();
    LCD_DC_HIGH();
    
    for (uint32_t i = 0; i < total_pixels; i++) {
        // st7735s_write_color(color);
        
        lcd_write_bus(color>>8);
        LCD_WR_LOW();
        LCD_WR_HIGH();

        lcd_write_bus(color & 0xFF);
        LCD_WR_LOW();
        LCD_WR_HIGH();
    }
    LCD_CS_HIGH();
}

void lcd_fill_rect(uint16_t x_start, uint16_t y_start, uint16_t width, uint16_t height, uint16_t color)
{
    // st7735s_fill_rect(x_start, y_start, width, height, color);
    st7735s_fill_rect_ext(x_start, y_start, width, height, color);
}

void st7735s_display_image(uint16_t x0, uint16_t y0, uint16_t width, uint16_t height, const uint16_t *image) {
    uint32_t total_pixels = width * height;
    st7735s_set_window(x0, y0, x0 + width - 1, y0 + height - 1);

    for (uint32_t i = 0; i < total_pixels; i++) {
        st7735s_write_data(image[i] >> 8);
        st7735s_write_data(image[i] & 0xFF);
    }
}


void lcd_draw_char(const char *char_data, uint16_t x, uint16_t y,
                            uint16_t width, uint16_t height, 
                            uint16_t fg_color, uint16_t bg_color)
{  							  
    uint16_t temp, j ,i;
    uint16_t y0 = y;

    uint16_t bytes = (height / 8 + ((height % 8) ? 1:0 )) * width; // Index for f0046_data

    for (i = 0; i < bytes; i++) {
        temp = char_data[i];
        for (j = 0; j < 8; j++) {			    
            if (temp & 0x01)
                st7735s_draw_pixel(x, y, fg_color);
            else
                st7735s_draw_pixel(x, y, bg_color);

            temp >>= 1;
            y++;

            if (y >= LCD_HEIGHT) return;
            
            if ((y - y0) == height) {
                y = y0;
                x++;
                if (x >= LCD_WIDTH) return;
                break;
            }
        }  	 
    }  	    	   	 	  
}

void lcd_draw_text(font_t *font, const char *str, uint16_t x, uint16_t y, 
                    uint16_t fg_color, uint16_t bg_color) {
    uint16_t x_offset = x;
    uint16_t width, height;
    uint32_t code;
    const char *p = str;

    if (p == NULL || *p == '\0') {
        return;
    }

    while (*p != '\0' && p != NULL) {
        p = get_next_char_code(p, &code);
        const char *font_data = get_char_data(code, font, &width, &height); 
        
        if (font_data) {
            lcd_draw_char(font_data, x_offset, y, width, height, fg_color, bg_color);
            x_offset += width;
        }
        
        if (x_offset + width > LCD_WIDTH) {
            break;
        }
    }
}


// Bresenham line
void lcd_draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color) {
    int16_t dx = abs(x1 - x0);
    int16_t dy = -abs(y1 - y0);
    int16_t sx = x0 < x1 ? 1 : -1;
    int16_t sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy, e2;

    while (1) {
        st7735s_draw_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void lcd_draw_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color) {
    lcd_draw_line(x, y, x + width - 1, y, color); // 上边
    lcd_draw_line(x, y + height - 1, x + width - 1, y + height - 1, color); // 下边
    lcd_draw_line(x, y, x, y + height - 1, color); // 左边
    lcd_draw_line(x + width - 1, y, x + width - 1, y + height - 1, color); // 右边
}



void st7735s_display_off(void) {
    st7735s_write_command(0x28); // Display OFF
}

void st7735s_display_on(void) {
    st7735s_write_command(0x29); // Display ON
}

// #define IMG_WIDTH  20
// #define IMG_HEIGHT 40

// const uint16_t test_image[IMG_HEIGHT][IMG_WIDTH] = {
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},

//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F},
//     {0xF800, 0xE800, 0xD800, 0xC800, 0xB800, 0xA800, 0x9800, 0x8800, 0x7800, 0x6800,
//      0x5800, 0x4800, 0x3800, 0x2800, 0x1800, 0x0800, 0x0010, 0x0018, 0x001C, 0x001F}
// };
