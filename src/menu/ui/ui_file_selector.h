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

#ifndef __UI_FILE_SELECTOR_H__
#define __UI_FILE_SELECTOR_H__

#include <ws.h>
#include "../filelist.h"

int ui_file_selector_get_file_icon_idx(const char __far *ext);
void ui_file_selector_draw_icon(uint16_t x, uint16_t y, uint16_t icon_idx, uint16_t style);

void ui_file_selector(void);
bool ui_file_selector_default_predicate(const FILINFO __far *fno, const char __far *ext);
int16_t ui_file_selector_scan_directory(const char *path, filinfo_predicate_t predicate, uint16_t *count);

// ui_file_selector_options.c
int ui_file_selector_actions_bfb(void);
bool ui_file_selector_options(const char __far *filename, uint8_t attrib);

#endif /* __UI_FILE_SELECTOR_H__ */
