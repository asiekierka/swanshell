/**
 * Copyright (c) 2024 Adrian Siekierka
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

#include <stdbool.h>
#include <stdio.h>
#include <ws.h>
#include <ws/display.h>
#include <ws/memory.h>
#include <ws/system.h>
#include <wsx/planar_convert.h>
#include "bitmap.h"
#include "cart/status.h"
#include "strings.h"
#include "ui.h"
#include "ui/theme.h"
#include "settings.h"
#include "../../../build/menu/assets/menu/bar_icons.h"
#include "../../../build/menu/assets/menu/icons.h"
#include "../../../build/menu/assets/menu/screen_patterns.h"
#include "lang.h"
#include "config.h"
#include "util/color.h"

__attribute__((section(".iramx_1b88")))
uint16_t ui_screen_fg[32 * 18 - 4];

__attribute__((section(".iramx_2000")))
ws_display_tile_t ui_tiles[512];

__attribute__((section(".iramCx_4000"), retain))
ws_display_tile_4bpp_t ui_tiles_c1[512];
__attribute__((section(".iramCx_8000"), retain))
ws_display_tile_4bpp_t ui_tiles_c2[512];

bitmap_t ui_bitmap;
static uint8_t icons_visible;

// bit0-1: 0 - not checked, 2 - checked, not found; 1 - checked, found
static uint8_t wallpaper_status;

static void ui_fill_bar(uint16_t y, uint8_t style) {
    if (!ws_system_is_color_active()) {
	    bitmap_rect_fill(&ui_bitmap, 0, y, screen_width, 8, BITMAP_COLOR_2BPP(2));
	    return;
    }
    switch (style) {
    case THEME_BAR_STYLE_SOLID: {
        bitmap_rect_fill(&ui_bitmap, 0, y, screen_width, 8, BITMAP_COLOR(2, 0xE, BITMAP_COLOR_MODE_STORE));
    } break;
    case THEME_BAR_STYLE_TRANSPARENT: {
        bitmap_rect_fill(&ui_bitmap, 0, y, screen_width, 8, BITMAP_COLOR(0, 0xE, BITMAP_COLOR_MODE_STORE));
    } break;
    case THEME_BAR_STYLE_GRADIENT_LR: {
        for (int i = 0; i < 7; i++) {
            int x0 = (screen_width * i) / 7;
            int x1 = (screen_width * (i + 1)) / 7;
            bitmap_rect_fill(&ui_bitmap, x0, y, x1 - x0, 8, BITMAP_COLOR(i * 2 + 2, 0xE, BITMAP_COLOR_MODE_STORE));
        }
    } break;
    case THEME_BAR_STYLE_GRADIENT_UD: {
        for (int i = 0; i < 4; i++) {
            bitmap_rect_fill(&ui_bitmap, 0, y + i * 2, screen_width, 2, BITMAP_COLOR(i * 4 + 2, 0xE, BITMAP_COLOR_MODE_STORE));
        }
    } break;
    }
}

void ui_draw_titlebar(const char __far* text) {
    bitmap_rect_fill(&ui_bitmap, 0, 0, screen_width, 8, BITMAP_COLOR(0, 1, BITMAP_COLOR_MODE_STORE));
    if (text != NULL) {
        bitmapfont_set_active_font(font8_bitmap);
        bitmapfont_draw_string(&ui_bitmap, 2, 0, text, screen_width - 4);
    }
}

static void ui_draw_icon(int x, int idx) {
    const uint8_t __far* src;
    uint8_t *dest;
    if (!bitmap_rotation) {
        src = &gfx_bar_icons_rot[idx * 8];
        dest = ((uint8_t*) ui_bitmap.start) + (ui_bitmap.y_pitch * x * 8);
    } else {
        src = &gfx_bar_icons[idx * 8];
        dest = ((uint8_t*) ui_bitmap.start) + (ui_bitmap.x_pitch * x) + (ui_bitmap.y_pitch * (screen_height - 8));
    }
    if (ui_bitmap.bpp == 4) {
        dest[0x00] = src[0x0];
        dest[0x04] = src[0x1];
        dest[0x08] = src[0x2];
        dest[0x0c] = src[0x3];
        dest[0x10] = src[0x4];
        dest[0x14] = src[0x5];
        dest[0x18] = src[0x6];
        dest[0x1c] = src[0x7];
    } else {
        dest[0x00] = src[0x0];
        dest[0x02] = src[0x1];
        dest[0x04] = src[0x2];
        dest[0x06] = src[0x3];
        dest[0x08] = src[0x4];
        dest[0x0a] = src[0x5];
        dest[0x0c] = src[0x6];
        dest[0x0e] = src[0x7];
    }
}

uint16_t ui_icon_update(void) {
    if (!icons_visible) return screen_width;
    uint16_t prev_icon_pos = icons_visible;
    uint16_t icon_pos = (screen_width >> 3);
    bool mcu_present = cart_status.present & CART_PRESENT_MCU;
    bool mcu_info_ok = cart_status.present & CART_PRESENT_MCU_INFO_OK;
    bool mcu_data_valid = mcu_present && cart_status.version >= CART_FW_VERSION_1_1_0 && mcu_info_ok;

    if (!mcu_present) {
        ui_draw_icon(--icon_pos, UI_BAR_ICON_MCU_ERROR);
    }

    if (mcu_data_valid) {
        if (cart_status.mcu_info.status & NILE_MCU_NATIVE_INFO_BATTERY_OK) {
            ui_draw_icon(--icon_pos, UI_BAR_ICON_BATTERY_3);
        } else {
            ui_draw_icon(--icon_pos, UI_BAR_ICON_BATTERY_NONE);
        }
    }

    if (!(inportb(WS_SYSTEM_CTRL_PORT) & WS_SYSTEM_CTRL_IPL_LOCK))
        ui_draw_icon(--icon_pos, UI_BAR_ICON_BOOTROM_UNLOCK);

    if (mcu_data_valid) {
        if (cart_status.mcu_info.status & NILE_MCU_NATIVE_INFO_USB_CONNECT) {
            ui_draw_icon(--icon_pos, UI_BAR_ICON_USB_CONNECT);
        } else if (cart_status.mcu_info.status & NILE_MCU_NATIVE_INFO_USB_DETECT) {
            ui_draw_icon(--icon_pos, UI_BAR_ICON_USB_DETECT);
        }
    } else if (cart_status.present & CART_PRESENT_MCU_INFO_ERROR) {
        ui_draw_icon(--icon_pos, UI_BAR_ICON_MCU_ERROR);
    }

    if (prev_icon_pos < icon_pos) {
        for (int i = prev_icon_pos; i < icon_pos; i++)
            ui_draw_icon(i, UI_BAR_ICON_NONE);
    }
    icons_visible = icon_pos;

    return icon_pos * 8;
}

void ui_hide_icons(void) {
    icons_visible = 0;
}

void ui_draw_statusbar_lr(const char __far* text, const char __far* right_text) {
    icons_visible = right_text == NULL ? (screen_width >> 3) : 0;
    uint16_t icon_end = ui_icon_update();
    bitmap_rect_fill(&ui_bitmap, 0, screen_height-8, icon_end, 8, BITMAP_COLOR(0, 1, BITMAP_COLOR_MODE_STORE));
    bitmapfont_set_active_font(font8_bitmap);
    if (text != NULL) {
        bitmapfont_draw_string(&ui_bitmap, 2, screen_height-8, text, icon_end - 4);
    }
    if (right_text != NULL) {
        bitmapfont_draw_string(&ui_bitmap, screen_width - 2 - bitmapfont_get_string_width(right_text, screen_width), screen_height-8, right_text, screen_width);
    }
}

void ui_draw_statusbar(const char __far* text) {
    ui_draw_statusbar_lr(text, NULL);
}

#define INIT_SCREEN_PATTERN(screen_loc, pal, ofs) \
    { \
        int ip = (ofs); \
        for (int ix = 0; ix < WS_DISPLAY_WIDTH_TILES; ix++) { \
            for (int iy = 0; iy < WS_DISPLAY_HEIGHT_TILES; iy++) { \
                ws_screen_put_tile(screen_loc, (pal) | (ip++), ix, iy); \
            } \
        } \
    }

void ui_init_palettes() {
    bool color = ws_system_is_color_active();

    if (color) {
        outportb(WS_DISPLAY_BACK_PORT, UI_PAL_WALLPAPER << 4);
    } else {
        // TODO: Add gamma configuration option.
        //
        // STN (color correction):
        // WS_DISPLAY_SHADE_LUT(0, 5, 8, 11, 12, 13, 14, 15)
        //
        // IPS (no color correction):
        // WS_DISPLAY_SHADE_LUT(0, 2, 4, 6, 9, 11, 13, 15)
        ws_display_set_shade_lut(WS_DISPLAY_SHADE_LUT(0, 3, 5, 7, 9, 11, 13, 15));
        outportb(WS_DISPLAY_BACK_PORT, 0);
    }

    if (theme_initialized()) {
        ws_bank_with_rom0(theme_get_bank(), {
            theme_header_t __far *header = THEME_MEM_HEADER(WS_ROM0_SEGMENT);
            if (color) {
                WS_DISPLAY_COLOR_MEM(UI_PAL_TBAR)[1] = header->tbar.foreground_color;
                for (int i = 0; i < 7; i++) {
                    int ratio = 255 * i / (7 - 1);
                    WS_DISPLAY_COLOR_MEM(UI_PAL_TBAR)[i * 2 + 2] = color_rgb4_mix(header->tbar.background_col_a, header->tbar.background_col_b, ratio);
                    WS_DISPLAY_COLOR_MEM(UI_PAL_TBAR)[i * 2 + 3] = header->tbar.foreground_color;
                }

                WS_DISPLAY_COLOR_MEM(UI_PAL_BBAR)[1] = header->bbar.foreground_color;
                for (int i = 0; i < 7; i++) {
                    int ratio = 255 * i / (7 - 1);
                    WS_DISPLAY_COLOR_MEM(UI_PAL_BBAR)[i * 2 + 2] = color_rgb4_mix(header->bbar.background_col_a, header->bbar.background_col_b, ratio);
                    WS_DISPLAY_COLOR_MEM(UI_PAL_BBAR)[i * 2 + 3] = header->bbar.foreground_color;
                }

                WS_DISPLAY_COLOR_MEM(0)[0] = header->background_color;
                WS_DISPLAY_COLOR_MEM(0)[1] = header->foreground_color;
                WS_DISPLAY_COLOR_MEM(0)[2] = header->dialog_color;
                WS_DISPLAY_COLOR_MEM(0)[3] = header->foreground_color;
                WS_DISPLAY_COLOR_MEM(1)[3] = header->dialog_color;
                WS_DISPLAY_COLOR_MEM(1)[2] = header->foreground_color;
                WS_DISPLAY_COLOR_MEM(1)[1] = header->dialog_color;
                if (!ui_has_wallpaper()) {
                    WS_DISPLAY_COLOR_MEM(4)[0] = header->background_color;
                    WS_DISPLAY_COLOR_MEM(4)[2] = header->background_color;
                    WS_DISPLAY_COLOR_MEM(5)[2] = header->foreground_color;
                }

                ws_gdma_copyp(WS_DISPLAY_COLOR_MEM(0) + 4, gfx_icons_palcolor + 8, gfx_icons_palcolor_size - 8);
                ws_gdma_copyp(WS_DISPLAY_COLOR_MEM(1) + 4, gfx_icons_palcolor + 8, gfx_icons_palcolor_size - 8);

                if (color_rgb4_to_greyscale(header->background_color) < 2) {
                    // brighten dark colors in non-selected palette
                    for (int i = 4; i < 16; i++) {
                        WS_DISPLAY_COLOR_MEM(0)[i] = color_rgb4_mix(WS_DISPLAY_COLOR_MEM(0)[i], 0xFFF, 64);
                    }
                    ws_gdma_copyp(WS_DISPLAY_COLOR_MEM(1) + 4, WS_DISPLAY_COLOR_MEM(0) + 4, 24);
                }
            } else {
                bool dark = theme_has_feature(THEME_FEATURE_MONO_DARK_MODE);
                if (dark) {
                    outportw(WS_SCR_PAL_0_PORT, 0x5207);
                    outportw(WS_SCR_PAL_1_PORT, 0x2570);
                } else {
                    outportw(WS_SCR_PAL_0_PORT, 0x5270);
                    outportw(WS_SCR_PAL_1_PORT, 0x2507);
                }
                outportb(WS_SCR_PAL_2_PORT, 0x70);
                outportb(WS_SCR_PAL_3_PORT, 0x70);
                outportb(WS_SCR_PAL_2_PORT + 1, ui_rgb_to_shade(header->tbar.background_col_a) | (ui_rgb_to_shade(header->tbar.foreground_color) << 4));
                outportb(WS_SCR_PAL_3_PORT + 1, ui_rgb_to_shade(header->bbar.background_col_a) | (ui_rgb_to_shade(header->bbar.foreground_color) << 4));
            }
        });
    } else {
        if (color) {
            ws_gdma_copyp(WS_DISPLAY_COLOR_MEM(0) + 4, gfx_icons_palcolor + 8, gfx_icons_palcolor_size - 8);
            // palette 0 - icon palette
            WS_DISPLAY_COLOR_MEM(0)[0] = 0xFFF;
            WS_DISPLAY_COLOR_MEM(0)[1] = 0x000;
            WS_DISPLAY_COLOR_MEM(0)[2] = 0xFFF;
            WS_DISPLAY_COLOR_MEM(0)[3] = 0x000;

            // palette 1 - icon palette (selected)
            ws_gdma_copyp(WS_DISPLAY_COLOR_MEM(1) + 1, WS_DISPLAY_COLOR_MEM(0) + 1, 30);
            WS_DISPLAY_COLOR_MEM(1)[1] ^= 0xFFF;
            WS_DISPLAY_COLOR_MEM(1)[2] ^= 0xFFF;
            WS_DISPLAY_COLOR_MEM(1)[3] ^= 0xFFF;

            // palette 2 - titlebar palette
            WS_DISPLAY_COLOR_MEM(2)[0] = 0xFFF;
            WS_DISPLAY_COLOR_MEM(2)[1] = 0x000;
            for (int i = 0; i < 7; i++) {
                WS_DISPLAY_COLOR_MEM(2)[i * 2 + 2] = SETTING_THEME_ACCENT_COLOR_DEFAULT;
                WS_DISPLAY_COLOR_MEM(2)[i * 2 + 3] = 0xFFF;
            }

            // palette 3 - statusbar palette
            memcpy(WS_DISPLAY_COLOR_MEM(3), WS_DISPLAY_COLOR_MEM(2), 32);

            WS_DISPLAY_COLOR_MEM(4)[0] = 0xFFF;
            WS_DISPLAY_COLOR_MEM(4)[2] = 0xFFF;
        } else {
            // palette 0 - icon palette
            outportw(WS_SCR_PAL_0_PORT, 0x5270);
            // palette 1 - icon palette (selected)
            outportw(WS_SCR_PAL_1_PORT, 0x2507);
            // palette 2 - titlebar palette
            outportw(WS_SCR_PAL_2_PORT, 0x0370);
            // palette 3 - statusbar palette
            outportw(WS_SCR_PAL_3_PORT, 0x0370);
        }
    }
}

void ui_init(void) {
    ui_hide();
    icons_visible = 0;
    wallpaper_status = 0;
    bool color = ws_system_is_color_model();

    // initialize palettes
    if (color && !(settings.file_flags & SETTING_DEV_FORCE_MONO)) {
        ws_system_set_mode(WS_MODE_COLOR_4BPP);
        ui_bitmap = BITMAP(WS_TILE_4BPP_MEM(0), WS_DISPLAY_WIDTH_TILES, WS_DISPLAY_HEIGHT_TILES, 4);

        // Initialize tile 511 as wallpaper stand-in
        ws_memset32(WS_TILE_4BPP_MEM(0x1FF), 0x0000FF00, 32);
    } else {
        if (color) {
            ws_system_set_mode(WS_MODE_MONO);
        }
        ui_bitmap = BITMAP(WS_TILE_MEM(0), WS_DISPLAY_WIDTH_TILES, WS_DISPLAY_HEIGHT_TILES, 2);
    }
    ui_init_palettes();

    outportb(WS_SCR_BASE_PORT, WS_SCR_BASE_ADDR1(0x3800) | WS_SCR_BASE_ADDR2(ui_screen_fg));
    outportw(WS_SCR2_SCRL_X_PORT, ((14*8) << 8) + (4*8));
}

void ui_hide(void) {
    outportw(WS_DISPLAY_CTRL_PORT, 0);
}

bool ui_has_wallpaper(void) {
    return (wallpaper_status & 3) == 1;
}

__attribute__((always_inline))
static inline void ui_show_inner(void) {
    uint8_t ctrl = inportb(WS_DISPLAY_CTRL_PORT) & ~0x3;
    outportb(WS_DISPLAY_CTRL_PORT, ctrl | WS_DISPLAY_CTRL_SCR2_ENABLE | (ws_system_is_color_active() ? WS_DISPLAY_CTRL_SCR1_ENABLE : 0));
}

void ui_unload_wallpaper(void) {
    wallpaper_status = 0;
    if (ws_system_get_mode() == WS_MODE_COLOR_4BPP) {
        ws_screen_fill_tiles(ui_screen_bg, 0x1FF | WS_SCREEN_ATTR_PALETTE(4), 0, 0, 28, 18);
    }
    ui_init_palettes();
    ui_show_inner();
}

static inline bool ui_load_wallpaper(uint16_t feature) {
    ws_bank_with_rom0(theme_get_bank(), {
        const uint8_t __far *data = theme_get_pointer(feature, WS_ROM0_SEGMENT);
        if (data != NULL) {
#ifdef CONFIG_UI_PRECOMPUTED_SCREEN_PATTERNS
            ws_gdma_copyp(ui_screen_bg, ui_layout_wallpaper_data, sizeof(ui_layout_wallpaper_data));
#else
            INIT_SCREEN_PATTERN(ui_screen_bg, WS_SCREEN_ATTR_PALETTE(UI_PAL_WALLPAPER), WS_SCREEN_ATTR_BANK(1));
#endif
			ws_gdma_copyp(WS_DISPLAY_COLOR_MEM(UI_PAL_WALLPAPER), data, 32);
			uint8_t translucency = THEME_MEM_HEADER(WS_ROM0_SEGMENT)->selection_translucency;
            for (int i = 1; i < 16; i++) {
            	WS_DISPLAY_COLOR_MEM(5)[i] = color_rgb4_mix(WS_DISPLAY_COLOR_MEM(1)[2], WS_DISPLAY_COLOR_MEM(4)[i], translucency << 4);
            }
            ws_gdma_copyp(WS_TILE_4BPP_MEM(512), data + 32, 16128);
            return true;
        }
    });
    return false;
}

void ui_show(void) {
    if (ws_system_get_mode() == WS_MODE_COLOR_4BPP) {
        bool theme_present = theme_initialized();
        bool draw_tiles = wallpaper_status == 0;
        if (!wallpaper_status && theme_present) {
            wallpaper_status = 2;
            if (ui_load_wallpaper(bitmap_rotation ? THEME_FEATURE_WALLPAPER_HORIZONTAL : THEME_FEATURE_WALLPAPER_VERTICAL)) {
                wallpaper_status = 1;
                draw_tiles = false;
            }
        }
        if (draw_tiles) {
            ws_screen_fill_tiles(ui_screen_bg, 0x1FF | WS_SCREEN_ATTR_PALETTE(4), 0, 0, 28, 18);
        }
    }
    ui_show_inner();
}

void ui_layout_clear_pattern(void) {
#ifdef CONFIG_UI_PRECOMPUTED_SCREEN_PATTERNS
    memcpy(ui_screen_fg, ui_layout_clear_data, sizeof(ui_layout_clear_data));
#else
    INIT_SCREEN_PATTERN(ui_screen_fg, pal, 0);
#endif
}

void ui_layout_clear(uint16_t pal) {
    icons_visible = 0;
    // bitmap_rect_clear(&ui_bitmap, 0, 0, screen_width, screen_height);
    memset(ui_bitmap.start, 0, (WS_DISPLAY_WIDTH_PIXELS / 8 * WS_DISPLAY_HEIGHT_PIXELS) * ui_bitmap.bpp);
    ui_layout_clear_pattern();
}

static inline void ui_layout_bars_pattern(void) {
    memcpy(ui_screen_fg, !bitmap_rotation ? ui_layout_bars_v_data : ui_layout_bars_h_data, sizeof(ui_layout_clear_data));
    // INIT_SCREEN_PATTERN(ui_screen_fg, (!bitmap_rotation ? (ix == 0 || ix == 27) : (iy == 0 || iy == 17)) ? WS_SCREEN_ATTR_PALETTE(2) : 0, 0);
}

void ui_layout_bars_clear_palettes(void) {
    ui_layout_bars_pattern();
}

void ui_layout_bars_clear(void) {
    bitmap_rect_clear(&ui_bitmap, 0, 8, screen_width, screen_height - 16);
}

void ui_layout_bars_init(void) {
    ui_layout_bars_pattern();
    ws_bank_with_rom0(theme_get_bank(), {
        ui_fill_bar(0, theme_initialized() ? (THEME_MEM_HEADER(WS_ROM0_SEGMENT)->tbar.background_col_a >> THEME_BAR_STYLE_SHIFT) : 0);
        ui_fill_bar(screen_height - 8, theme_initialized() ? (THEME_MEM_HEADER(WS_ROM0_SEGMENT)->bbar.background_col_a >> THEME_BAR_STYLE_SHIFT) : 0);
    });
}

void ui_screen_modify_tiles(void ws_iram *dest, uint16_t mask, uint16_t value, uint16_t x, uint16_t y, uint16_t width, uint16_t height) {
    if (!bitmap_rotation) {
        ws_screen_modify_tiles(dest, mask, value, WS_DISPLAY_WIDTH_TILES - height - y, x, height, width);
    } else {
        ws_screen_modify_tiles(dest, mask, value, x, y, width, height);
    }
}
