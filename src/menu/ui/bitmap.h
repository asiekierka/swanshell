/**
 * Copyright (c) 2024, 2025 Adrian Siekierka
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

#ifndef BITMAP_H_
#define BITMAP_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <wonderful.h>

// 0 - vertical
// 1 - horizontal
// 2 - vertical, forced horizontal
// 3 - horizontal, forced horizontal
extern uint8_t bitmap_rotation;
extern uint8_t screen_width, screen_height;

// #define BITMAP_SUPPORT_1BPP

// Expected layout (tile order ABCDEFGH):
//
// AE ; width = 2
// BF ; height = 4
// CG ; bpp = 2
// DH ; pitch = 64
typedef struct {
    // Arguments
    uint16_t current_pitch;

    // Bitmap configuration
    uint16_t x_pitch; // Bytes
    uint8_t y_pitch; // Bytes (2 for 1/2 bpp, 4 for 4bpp)
    uint8_t x_shift; // 3 for 2/4bpp, 4 for 1bpp
    uint8_t bpp; // Bits per pixel (1, 2, 4)
    uint8_t width; // Width, in tiles
    uint8_t height; // Height, in tiles
    void __wf_iram* start; // Starting address
} bitmap_t;

#define BITMAP(start, width, height, bpp) ((bitmap_t) { \
        0, \
        ((height) * ((bpp) == 4 ? 4 : 2) * 8), \
        (bpp) == 4 ? 4 : 2, \
        (bpp) == 1 ? 4 : 3, \
        (bpp), (width), (height), (start) \
    })

#ifdef BITMAP_SUPPORT_1BPP
#define BITMAP_GET_X_SHIFT(bitmap) ((bitmap)->x_shift)
#else
#define BITMAP_GET_X_SHIFT(bitmap) (3)
#endif

#define BITMAP_COLOR_MODE_STORE    0x000
#define BITMAP_COLOR_MODE_XOR      0x100
#define BITMAP_COLOR(value, mask, mode) ((value) | ((mask) << 4) | (mode))
#define BITMAP_COLOR_2BPP(value) BITMAP_COLOR(value, 3, BITMAP_COLOR_MODE_STORE)
#define BITMAP_COLOR_4BPP(value) BITMAP_COLOR(value, 15, BITMAP_COLOR_MODE_STORE)

void bitmap_set_screen_rotation(bool vertical);
bool bitmap_set_screen_force_horizontal(bool forced);

void bitmap_clear(const bitmap_t *bitmap);
void bitmap_rect_draw(bitmap_t *bitmap, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color, bool rounded);
void bitmap_rect_fill(bitmap_t *bitmap, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
static inline void bitmap_rect_clear(bitmap_t *bitmap, uint16_t x, uint16_t y, uint16_t width, uint16_t height) {
    bitmap_rect_fill(bitmap, x, y, width, height, BITMAP_COLOR_4BPP(0));
}
static inline void bitmap_hline(bitmap_t *bitmap, uint16_t x, uint16_t y, uint16_t length, uint16_t color) {
    bitmap_rect_fill(bitmap, x, y, length, 1, color);
}
void bitmap_vline(bitmap_t *bitmap, uint16_t x, uint16_t y, uint16_t length, uint16_t color);
void bitmap_draw_glyph(const bitmap_t *bitmap, uint16_t xofs, uint16_t yofs, uint16_t w, uint16_t h, uint16_t layer, const uint8_t __far* font_data);
void bitmap_vscroll_row(const bitmap_t *bitmap, uint16_t ix, uint16_t row_from, uint16_t row_to, uint16_t height);

#define font8_bitmap 0
#define font16_bitmap 2

typedef struct __attribute__((packed)) {
    uint16_t magic;
    uint8_t version_minor;
    uint8_t version_major;
    uint16_t lut_offset;
    uint16_t max_codepoint_8;
    uint16_t error_offset;
    uint8_t error_bank;
    uint8_t font_height;
} bitmapfont_header_t;

#define BITMAPFONT_HEADER_MAGIC 0x6653

void bitmapfont_update_active_font(void);
void bitmapfont_set_active_font(uint16_t font);

/**
 * Get the height of the currently active font, in pixels.
 */
uint16_t bitmapfont_get_font_height(void);

/**
 * Get the width of a character code.
 *
 * @param ch Unicode character code.
 */
uint16_t bitmapfont_get_char_width(uint32_t ch);

/**
 * Draw a character on a bitmap.
 *
 * @param bitmap Bitmap instance.
 * @param xofs Starting X position.
 * @param yofs Starting Y position.
 * @param ch Unicode character code.
 */
uint16_t bitmapfont_draw_char(const bitmap_t *bitmap, uint16_t xofs, uint16_t yofs, uint32_t ch);

/**
 * Get the width of a drawn UTF-8 string.
 *
 * @param str String to draw.
 * @param max_width Maximum width to draw, in pixels - characters going past that width will be trimmed.
 * @return The total width of the glyphs that would be drawn.
 */
uint16_t bitmapfont_get_string_width(const char __far* str, uint16_t max_width);

/**
 * Draw an UTF-8 string on a bitmap.
 *
 * @param bitmap Bitmap instance.
 * @param xofs Starting X position.
 * @param yofs Starting Y position.
 * @param str String to draw.
 * @param max_width Maximum width to draw, in pixels - characters going past that width will be trimmed.
 * @return The total width of the glyphs drawn.
 */
uint16_t bitmapfont_draw_string(const bitmap_t *bitmap, uint16_t xofs, uint16_t yofs, const char __far* str, uint16_t max_width);

/**
 * Draw an UTF-16 string on a bitmap.
 *
 * @param bitmap Bitmap instance.
 * @param xofs Starting X position.
 * @param yofs Starting Y position.
 * @param str String to draw.
 * @param max_width Maximum width to draw, in pixels - characters going past that width will be trimmed.
 * @return The total width of the glyphs drawn.
 */
uint16_t bitmapfont_draw_string_utf16(const bitmap_t *bitmap, uint16_t xofs, uint16_t yofs, const uint16_t __far* str, uint16_t max_width);

/**
 * Calculate the width and height of a box required to hold a string.
 *
 * @param str UTF-8 string to draw.
 * @param width Pointer to box width; should be initially set to the maximum width allowed.
 * @param height Pointer to box height.
 * @param linegap Additional vertical gap between lines, in pixels.
 */
void bitmapfont_get_string_box(const char __far* str, uint16_t *width, uint16_t *height, int linegap);

/**
 * Center the text in the string box.
 */
#define BITMAPFONT_BOX_ALIGN_CENTER 0x0001
/**
 * Right-align the text in the string box.
 */
#define BITMAPFONT_BOX_ALIGN_RIGHT 0x0002

/**
 * Calculate the width and height of a box required to hold a string.
 *
 * @param bitmap Bitmap instance.
 * @param xofs Starting X position.
 * @param yofs Starting Y position.
 * @param str UTF-8 string to draw.
 * @param width Box width.
 * @param linegap Additional vertical gap between lines, in pixels.
 * @param flags BITMAPFONT_BOX_ALIGN_CENTER.
 */
uint16_t bitmapfont_draw_string_box(const bitmap_t *bitmap, uint16_t xofs, uint16_t yofs, const char __far* str, uint16_t width, int linegap, uint16_t flags);

#endif /* BITMAP_H_ */
