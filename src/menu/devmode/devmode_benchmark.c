/**
 * Copyright (c) 2026 Adrian Siekierka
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
#include "config.h"
#ifdef CONFIG_ENABLE_DEV_MODE
#include "lang.h"
#include "settings.h"
#include "ui/bitmap.h"
#include "ui/ui.h"
#include "util/input.h"
#include "util/util.h"
#include <stdio.h>

static const char __far text[] = "The quick brown fox jumps over the lazy dog";
static const char __far result_text[] = "%d lines";

void devmode_benchmark_bitmapfont(void) {
	ui_layout_bars_clear();
	bitmapfont_set_active_font(font16_bitmap);
	HBL_PROFILE_START;
	for (int y = 16; y < (screen_height - 32); y += 16) {
		bitmapfont_draw_string(&ui_bitmap, 0, y, text, screen_width);
	}
	uint16_t lines;
	HBL_PROFILE_END_READ(lines);
	char buf[32];
	sprintf(buf, result_text, lines);
	bitmapfont_draw_string(&ui_bitmap, 0, screen_height - 24, buf, screen_width);
	input_wait_any_key();
}

#endif
