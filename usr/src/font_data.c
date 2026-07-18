#include "font_data.h"

font_t songti_regular_20_font = {
    .char_info = songti_regular_20_char_set,
    .total_count = 134,
    .height = 20
};

font_t dengxian_regular_20_font = {
    .char_info = dengxian_regular_20_char_set,
    .total_count = 114,
    .height = 20
};

font_t inconsolata_bold_45_font = {
    .char_info = inconsolata_bold_45_char_set,
    .total_count = 11,
    .height = 45
};

font_t inconsolata_bold_30_font = {
    .char_info = inconsolata_bold_30_char_set,
    .total_count = 11,
    .height = 30
};

const char *get_next_char_code(const char *string, uint32_t *p_code)
{
    const char *p;
    uint32_t code;
	int bytes = 0;

    p = string;
    code = 0;

    if (p != NULL) {
        do {
			if ((*p & 0x80) == 0) {
            	// 1-byte character (ASCII)
            	code = *p;
				bytes = 1;
			} else if ((*p & 0xE0) == 0xC0) {
				// 2-byte character
				code = *p & 0x1F;
				bytes = 2;
			} else if ((*p & 0xF0) == 0xE0) {
				// 3-byte character
				code = *p & 0x0F;
				bytes = 3;
			} else if ((*p & 0xF8) == 0xF0) {
				// 4-byte character
				code = *p & 0x07;
				bytes = 4;
			} else {
				// Invalid UTF-8 byte
				// printf("Invalid UTF-8 sequence\n");
				// return;
			}
			// Read the remaining bytes
			for (int i = 1; i < bytes; ++i) {
				p++;
				if ((*p & 0xC0) != 0x80) {
					// printf("Invalid UTF-8 sequence\n");
					// return -1;
				}
				code = (code << 6) | (*p & 0x3F);
			}
			p++;
        } while(0);
    }
    *p_code = code;

    return p;
}


static const char_info_t *find_char_info(uint32_t code, font_t *font)
{
	if (font == NULL || font->char_info == NULL) {
		return NULL;
	}

	for (int i = 0; i < font->total_count; i++) {
		if (code == font->char_info[i].char_code) {
			return &font->char_info[i];
		}
	}

	return NULL;
}

const char* get_char_data(uint32_t code, font_t *font, uint16_t *width, uint16_t *height)
{
	const char_info_t *info;

	if (width == NULL || height == NULL) {
		return NULL;
	}

	*width = (font != NULL && font->height > 0) ? (font->height / 2U) : 0U;
	*height = (font != NULL) ? font->height : 0U;

	info = find_char_info(code, font);

	if (info == NULL && font == &dengxian_regular_20_font) {
		info = find_char_info(code, &songti_regular_20_font);
	}
	if (info == NULL && font == &songti_regular_20_font) {
		info = find_char_info(code, &dengxian_regular_20_font);
	}

	if (info == NULL && code != 0x003f) {
		info = find_char_info(0x003f, font);
	}

	if (info == NULL) {
		return NULL;
	}

	*width = info->width;
	*height = info->height;

	return info->data;
}

// static const unsigned char font_2713[] = {//✓
// 0x00,0x00,0x40,0x80,0x00,0x80,0x40,0x20,0x10,0x08,0x00,0x00,
// 0xf0,0xf0,0xf0,0xf0,0xf1,0xf0,0xf0,0xf0,0xf0,0xf0,0xf0,0xf0,
// };
