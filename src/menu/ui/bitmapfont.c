/**
 * Copyright (c) 2024, 2025, 2026 Adrian Siekierka
 *
 * swanshell is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version.
 *
 * swanshell is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with swanshell. If not, see <https://www.gnu.org/licenses/>.
 */

#include <string.h>
#include <wonderful.h>
#include <ws.h>
#include <wsx/utf8.h>
#include <nilefs.h>
#include "bitmap.h"
#include "config.h"
#include "lang.h"
#include "settings.h"
#include "strings.h"
#include "ui/ui_dialog.h"
#include "util/asset_heap.h"
#include "util/file.h"
#include "util/math.h"
#include "util/types.h"
#include "../../../build/menu/build/font_tiny8_bin.h"
#include "../../../build/menu/build/font_tiny16_bin.h"

uint8_t font_banks[4] = {0xFF, 0xFF, 0xFF, 0xFF};
uint16_t font_offsets[4] = {
    __builtin_ia16_FP_OFF(font_tiny8),
    __builtin_ia16_FP_OFF(font_tiny8),
    __builtin_ia16_FP_OFF(font_tiny16),
    __builtin_ia16_FP_OFF(font_tiny16)
};
uint8_t active_font = font16_bitmap;

void bitmapfont_set_active_font_inner(uint8_t value, bool quiet);

void bitmapfont_set_active_font(uint16_t font) {
    bitmapfont_set_active_font_inner(font | (bitmap_rotation ? 0 : 1), false);
}

void bitmapfont_update_active_font(void) {
    bitmapfont_set_active_font_inner((active_font & ~1) | (bitmap_rotation ? 0 : 1), true);
}

// __-prefixed functions corrupt/do not use ROM0; non-__-prefixed preserve/do not use ROM0

static inline bitmapfont_header_t __far* bitmapfont_get_header_ptr(void) {
    return MK_FP(WS_ROM0_SEGMENT, font_offsets[active_font]);
}

static const uint16_t __far* __bitmapfont_find_char(uint32_t ch) {
    uint16_t ch_high = ch >> 8;

    ws_bank_rom0_set(font_banks[active_font]);
    bitmapfont_header_t __far* header = bitmapfont_get_header_ptr();

    if (ch_high > header->max_codepoint_8)
        return NULL;

    uint8_t ch_low = ch & 0xFF;
    farptr_t __far* base_ptr = ((farptr_t __far*) MK_FP(WS_ROM0_SEGMENT, font_offsets[active_font] + header->lut_offset + 3 * ch_high));
    const uint8_t __far* base = MK_FP(WS_ROM0_SEGMENT, font_offsets[active_font] + base_ptr->offset + 2);
    size_t size = 5;
    if (base_ptr->bank) {
        ws_bank_rom0_set(base_ptr->bank + font_banks[active_font]);
    }
    uint16_t nmemb = *((const uint16_t __far*) (base - 2));
    if (nmemb == 0xFFFF) {
        const uint16_t __far* ptr = (const uint16_t __far*) (base + (ch_low << 2));
        if (*ptr == 0)
            return NULL;
        return ptr;
    }

    const uint8_t __far* pivot;
    size_t corr;

    while (nmemb) {
        /* algorithm needs -1 correction if remaining elements are an even number. */
        corr = nmemb & 1;
        nmemb >>= 1;
        pivot = (const uint8_t __far*) ((( const char __far* )base) + ( nmemb * size ));
        if (*pivot < ch_low) {
            base = (const uint8_t __far*) ((( const char __far* )pivot) + size);
            /* applying correction */
            nmemb -= ( 1 - corr );
        } else if (*pivot == ch_low) {
            return (const uint16_t __far*) (pivot + 1);
        }
    }

    return NULL;
}

static const uint16_t __far* __bitmapfont_get_error_glyph(void) {
    ws_bank_rom0_set(font_banks[active_font]);
    bitmapfont_header_t __far* header = bitmapfont_get_header_ptr();
    return ((const uint16_t __far*) (((const uint8_t __far*) header) + header->error_offset));
}

static inline uint16_t __bitmapfont_get_char_width(const uint16_t __far* data16) {
    if (!FP_SEG(data16))
        data16 = __bitmapfont_get_error_glyph();

    const uint8_t __far *data = (const uint8_t __far*) data16;
    if (bitmap_rotation) {
        return (data[2] & 0xF) + (data[3] & 0xF);
    } else {
        return (data[2] >> 4) + (data[3] >> 4);
    }
}

static inline uint16_t __bitmapfont_draw_char(const bitmap_t *bitmap, uint16_t xofs, uint16_t yofs, const uint16_t __far* data) {
    if (!FP_SEG(data))
        data = __bitmapfont_get_error_glyph();

    uint16_t x = data[1] & 0xF;
    uint16_t y = (data[1] >>  4) & 0xF;
    uint16_t w = (data[1] >>  8) & 0xF;
    uint16_t h = (data[1] >> 12) & 0xF;
    if (bitmap_rotation) {
        if (h) {
            const uint8_t __far* font_data = ((const uint8_t __far*) data) + data[0];
            bitmap_draw_glyph(bitmap, xofs + x, yofs + y, w, h, 0, font_data);
        }

        return x + w;
    } else {
        if (w) {
            const uint8_t __far* font_data = ((const uint8_t __far*) data) + data[0];
            bitmap_draw_glyph(bitmap, xofs + y, yofs + x, w, h, 0, font_data);
        }

        return y + h;
    }
}

uint16_t bitmapfont_get_font_height(void) {
    ws_bank_with_rom0(font_banks[active_font], {
        return bitmapfont_get_header_ptr()->font_height;
    });
}

uint16_t bitmapfont_get_char_width(uint32_t ch) {
    if (ch < 0x20) {
        return 0;
    }
    ws_bank_with_rom0(font_banks[active_font], {
        return __bitmapfont_get_char_width(__bitmapfont_find_char(ch));
    });
}

uint16_t bitmapfont_draw_char(const bitmap_t *bitmap, uint16_t xofs, uint16_t yofs, uint32_t ch) {
    if (ch < 0x20) {
        return 0;
    }
    return __bitmapfont_draw_char(bitmap, xofs, yofs, __bitmapfont_find_char(ch));
}

uint16_t bitmapfont_get_string_width(const char __far* str, uint16_t max_width) {
    uint32_t ch;
    uint16_t width = 0;

    ws_bank_with_rom0(font_banks[active_font], {
        while ((ch = wsx_utf8_decode_next(&str)) != 0) {
            if (ch < 0x20) {
                continue;
            }
            uint16_t new_width = width + __bitmapfont_get_char_width(__bitmapfont_find_char(ch));
            if (new_width > max_width)
                return width - CONFIG_FONT_CHAR_GAP;

            width = new_width + CONFIG_FONT_CHAR_GAP;
        }
    });

    return width - CONFIG_FONT_CHAR_GAP;
}

uint16_t bitmapfont_draw_string(const bitmap_t *bitmap, uint16_t xofs, uint16_t yofs, const char __far* str, uint16_t max_width) {
    uint32_t ch;
    uint16_t width = 0;

    ws_bank_with_rom0(font_banks[active_font], {
        while ((ch = wsx_utf8_decode_next(&str)) != 0) {
            if (ch < 0x20) {
                continue;
            }
            const uint16_t __far* data = __bitmapfont_find_char(ch);
            uint16_t new_width = width + __bitmapfont_get_char_width(data);
            if (new_width > max_width)
                return width - CONFIG_FONT_CHAR_GAP;

            uint16_t w = __bitmapfont_draw_char(bitmap, xofs, yofs, data) + CONFIG_FONT_CHAR_GAP;
            xofs += w;
            width += w;
        }
    });

    return width - CONFIG_FONT_CHAR_GAP;
}

uint16_t bitmapfont_draw_string_utf16(const bitmap_t *bitmap, uint16_t xofs, uint16_t yofs, const uint16_t __far* str, uint16_t max_width) {
    // FIXME: UTF-16 support
    uint16_t width = 0;

    ws_bank_with_rom0(font_banks[active_font], {
        while (*str != 0) {
            if (*str < 0x20) {
                str++; continue;
            }
            const uint16_t __far* data = __bitmapfont_find_char(*(str++));
            uint16_t new_width = width + __bitmapfont_get_char_width(data);
            if (new_width > max_width)
                return width - CONFIG_FONT_CHAR_GAP;

            uint16_t w = __bitmapfont_draw_char(bitmap, xofs, yofs, data) + CONFIG_FONT_CHAR_GAP;
            xofs += w;
            width += w;
        }
    });

    return width - CONFIG_FONT_CHAR_GAP;
}

typedef struct {
	const char __far *str; ///< Pointer to start of line
	const char __far *end; ///< Pointer to end of line, may have leading spaces that must be trimmed on the line start
	uint16_t width; ///< Width of line, in pixels
} bitmapfont_box_line_state_t;

static inline void __bitmapfont_box_line_start(bitmapfont_box_line_state_t *state, const char __far* str) {
	state->end = str;
	state->width = 0;
}

static bool __bitmapfont_box_line_next(bitmapfont_box_line_state_t *state, uint16_t max_width) {
	uint32_t ch;
    uint16_t width = 0;
    const char __far* break_str = NULL;
    uint16_t break_width = 0;

    const char __far *str = state->end;
    state->str = str;

	while (true) {
		uint16_t prev_width = width ? width - CONFIG_FONT_CHAR_GAP : 0;
		const char __far *prev_str = str;
        ch = wsx_utf8_decode_next(&str);
        if (ch == 0) {
        	state->end = prev_str;
         	state->width = prev_width;
            // Only return false when the line is just \0
          	return width > 0;
        } else {
	        bool is_soft_break = ch == ' ';
	        bool is_hard_break = ch == '\n';
	        // trim leading spaces/newlines
	        if ((is_soft_break || is_hard_break) && !width) {
				state->str = str;
	            continue;
	        }
	        if (is_hard_break) {
	        	state->end = prev_str;
	         	state->width = prev_width;
	          	return true;
	        } else {
				uint16_t char_width = 0;
				if (ch >= 0x20) {
					char_width = __bitmapfont_get_char_width(__bitmapfont_find_char(ch));
				}
	        	uint16_t new_width = width + char_width;
		        if (new_width > max_width) {
					if (break_str != NULL) {
				     	state->end = break_str;
				      	state->width = break_width;
					} else {
			        	state->end = prev_str;
			         	state->width = prev_width;
					}
					return true;
		        } else if (is_soft_break) {
		            break_str = prev_str;
		            break_width = prev_width;
				}
				width = new_width + CONFIG_FONT_CHAR_GAP;
	        }
        }
    }
}

void bitmapfont_get_string_box(const char __far* str, uint16_t *width, uint16_t *height, int linegap) {
	bitmapfont_box_line_state_t state;
    uint16_t max_width = 0;

    ws_bank_with_rom0(font_banks[active_font], {
    	__bitmapfont_box_line_start(&state, str);
        *height = 0;

        while (__bitmapfont_box_line_next(&state, *width)) {
        	if (max_width < state.width) {
         		max_width = state.width;
         	}
        	*height += bitmapfont_get_font_height() + linegap;
        }
    });

    *width = max_width;
    if (*height) *height -= linegap;
}

uint16_t bitmapfont_draw_string_box(const bitmap_t *bitmap, uint16_t xofs, uint16_t yofs, const char __far* str, uint16_t width, int linegap, uint16_t flags) {
	bitmapfont_box_line_state_t state;
	uint16_t start_yofs = yofs;

    ws_bank_with_rom0(font_banks[active_font], {
    	__bitmapfont_box_line_start(&state, str);
        while (__bitmapfont_box_line_next(&state, width)) {
        	uint16_t local_xofs = xofs;
	        if (flags & BITMAPFONT_BOX_ALIGN_CENTER) {
	            local_xofs += (width - state.width) >> 1;
	        } else if (flags & BITMAPFONT_BOX_ALIGN_RIGHT) {
	            local_xofs += (width - state.width);
	        }
         	while (state.str < state.end) {
            	uint32_t ch = wsx_utf8_decode_next(&state.str);
	            local_xofs += bitmapfont_draw_char(bitmap, local_xofs, yofs, ch) + CONFIG_FONT_CHAR_GAP;
	        }
            yofs += bitmapfont_get_font_height() + linegap;
        }
    });

    return yofs - start_yofs;
}

static int16_t bitmapfont_load_font(uint16_t id, const char __far *filename) {
    char buf[49];
    int16_t result;
    FIL fp;

    strcpy(buf, filename);
    result = f_open(&fp, buf, FA_OPEN_EXISTING | FA_READ);
    if (result != FR_OK) return result;

    uint16_t bank_count = (f_size(&fp) + 65535) >> 16;
    uint16_t start_bank = asset_heap_alloc_banks(bank_count);
    result = f_read_rom_banked(&fp, start_bank, f_size(&fp), NULL, NULL);
    result = f_close_result(&fp, result);
    if (result == FR_OK) {
        font_banks[id] = start_bank;
        font_offsets[id] = 0x0000;
    } else {
        asset_heap_free_last_banks(bank_count);
    }
    return result;
}

void bitmapfont_set_active_font_inner(uint8_t value, bool quiet) {
    if (value > 3) value = 0;
    active_font = value;

    if (settings.language != 0xFF && font_banks[active_font] == 0xFF) {
        const char __far *path;
        switch (active_font) {
        case 0: path = s_path_font8; break;
        case 1: path = s_path_font8v; break;
        case 2: path = s_path_font16; break;
        case 3: path = s_path_font16v; break;
        }
        if (active_font >= 2 && settings.language == SETTINGS_LANG_ZH_HANS) {
            if (active_font == 2 && f_exists_far(s_path_font16hans)) path = s_path_font16hans;
            if (active_font == 3 && f_exists_far(s_path_font16hansv)) path = s_path_font16hansv;
        }

        int16_t result = bitmapfont_load_font(active_font, path);
        if (result != FR_OK) {
            // Without fonts, all we can definitely display is English. Reset language.
			settings.language = 0;
			settings_language_update();

			if (!quiet) {
			    settings.language = 0xFF;
			    ui_dialog_error_check(result, lang_keys[LK_ERROR_TITLE_FONTS_LOAD], UI_DIALOG_ERROR_FLAG_CLEAR);
			    settings.language = 0;
			}
        }
        active_font = value;
    }
}
