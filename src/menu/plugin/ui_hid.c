/**
 * Copyright (c) 2025 Adrian Siekierka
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

#include <stdio.h>
#include <wonderful.h>
#include <ws.h>
#include <ws/display.h>
#include <ws/system.h>

#include "../lang.h"
#include "strings.h"
#include "cart/mcu.h"
#include "../main.h"
#include "../ui/ui.h"
#include "../util/input.h"
#include "ui/bitmap.h"

int ui_hidctrl(void) {
    bitmap_set_screen_force_horizontal(true);

	ui_layout_bars_clear();
    ui_draw_titlebar(lang_keys[LK_SUBMENU_OPTION_CONTROLLER_MODE]);
    ui_draw_statusbar(NULL);

    bitmapfont_set_active_font(font16_bitmap);

    ws_system_model_t model = ws_system_get_model();

    char bottom_text[65];
    uint16_t s1 = LK_CONTROLLER_MODE_ACTIVE;
    snprintf(bottom_text, sizeof(bottom_text)-1, lang_keys[LK_CONTROLLER_MODE_PRESS_TO_EXIT], model == WS_MODEL_PCV2 ? s_key_pcv2_clear : s_key_sound);
    uint16_t width1 = bitmapfont_get_string_width(lang_keys[s1], 65535);
    uint16_t width2 = bitmapfont_get_string_width(bottom_text, 65535);
    bitmapfont_draw_string(&ui_bitmap,
        (screen_width - width1) >> 1,
        (screen_height >> 1) - 20,
        lang_keys[s1], 65535);
    bitmapfont_draw_string(&ui_bitmap,
        (screen_width - width2) >> 1,
        (screen_height >> 1) + 4,
        bottom_text, 65535);

    // TODO: more than 75 Hz polling

    while (true) {
        wait_for_vblank();
        input_update();

        mcu_native_start();
        // test for exit key: 1 << 12 on PCv2, SOUND button on WS/WSC
        if (model == WS_MODEL_PCV2) {
            if (input_held & KEY_PCV2_CLEAR)
                break;
        } else {
            if (inportb(WS_LCD_ICON_LATCH_PORT) & (WS_LCD_ICON_LATCH_VOLUME | WS_LCD_ICON_LATCH_VOLUME_A | WS_LCD_ICON_LATCH_VOLUME_B))
                break;
        }

        // send HID update to MCU
        uint16_t hid_data = (input_held >> 1) & 0x7FF;
        mcu_native_hid_update(hid_data);
    }

    // disable buttons
    mcu_native_hid_update(0);

    bitmap_set_screen_force_horizontal(false);
    mcu_native_finish();

    return 0;
}
