#include "stdint.h"
#include "stdio.h"

#ifndef __FONT_DATA_H__
#define __FONT_DATA_H__

typedef struct {
	uint32_t char_code;
	const char *data;
	uint16_t width;	    //in pixels
	uint16_t height;	//in pixels
} char_info_t;

typedef struct {
	const char_info_t *char_info;
	uint32_t total_count;
	uint16_t height;
} font_t;

const char *get_next_char_code(const char *string, uint32_t *p_code);
const char* get_char_data(uint32_t code, font_t *font, uint16_t *width, uint16_t *height);



extern const char_info_t songti_regular_20_char_set[];
extern const char_info_t dengxian_regular_20_char_set[];
extern const char_info_t inconsolata_bold_45_char_set[];
extern const char_info_t inconsolata_bold_30_char_set[];

extern font_t songti_regular_20_font;
extern font_t dengxian_regular_20_font;
extern font_t inconsolata_bold_45_font;
extern font_t inconsolata_bold_30_font;

#endif
