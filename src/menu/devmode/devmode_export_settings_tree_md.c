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
#include "lang.h"
#include "settings.h"
#include <nilefs/ff.h>
#ifdef CONFIG_ENABLE_DEV_MODE

#include <stddef.h>
#include <wonderful.h>
#include <ws.h>
#include <nilefs.h>
#include "util/file.h"

#define TAB_DEPTH 2

static const char __far s_devmode_settings_tree_md[] = "/NILESWAN/Settings.md";

int16_t devmode_export_setting_category_md(FIL *fp, int depth, const setting_category_t __far *setting);

int16_t devmode_export_setting_md(FIL *fp, int depth, const setting_t __far *setting) {
	char buf[128];

	for (int i = 0; i < depth; i++) f_putc(' ', fp);
	f_putc('-', fp); f_putc(' ', fp);
	f_putc('*', fp); f_putc('*', fp);
	f_puts(lang_keys[setting->name], fp);
	f_putc('*', fp); f_putc('*', fp);
	if (setting->help != 0) {
		f_putc(' ', fp); f_putc('-', fp); f_putc(' ', fp);
		// print help string without newlines
		const char __far *str = lang_keys[setting->help];
		char c = 0, last_c = 0;
		while ((c = *(str++)) != 0) {
			if (c == '\n') {
				if (last_c == '\n') {
					continue;
				} else {
					f_putc(' ', fp);
				}
			} else {
				f_putc(c, fp);
			}
			last_c = c;
		}
	}
	if (setting->type == SETTING_TYPE_FLAG) {
		f_putc(' ', fp); f_putc('[', fp);
		f_puts(lang_keys[setting->flag.name_true], fp);
		f_putc(',', fp); f_putc(' ', fp);
		f_puts(lang_keys[setting->flag.name_false], fp);
		f_putc(']', fp);
	} else if (setting->type == SETTING_TYPE_CHOICE_BYTE) {
		f_putc(' ', fp); f_putc('[', fp);
		if (setting->flags & SETTING_FLAG_CHOICE_NAMED) {
			for (int i = setting->choice.min; i <= setting->choice.max; i++) {
				if (i > setting->choice.min) {
					f_putc(',', fp); f_putc(' ', fp);
				}
				buf[0] = 0; buf[sizeof(buf) - 1] = 0;
				setting->choice.name(i, buf, sizeof(buf) - 1);
				f_puts(buf, fp);
			}
		} else {
			buf[0] = 0; buf[sizeof(buf) - 1] = 0;
			setting->choice.name(setting->choice.min, buf, sizeof(buf) - 1);
			f_puts(buf, fp);
			f_putc(' ', fp); f_putc('-', fp); f_putc(' ', fp);
			buf[0] = 0; buf[sizeof(buf) - 1] = 0;
			setting->choice.name(setting->choice.max, buf, sizeof(buf) - 1);
			f_puts(buf, fp);
		}
		f_putc(']', fp);
	}
	if (f_putc('\n', fp) < 0) {
		return FR_INT_ERR;
	}
	if (setting->type == SETTING_TYPE_CATEGORY) {
		return devmode_export_setting_category_md(fp, depth + TAB_DEPTH, setting->category.value);
	} else {
		return FR_OK;
	}
}

int16_t devmode_export_setting_category_md(FIL *fp, int depth, const setting_category_t __far *setting) {
	int16_t result;
	for (int i = 0; i < setting->entry_count; i++) {
		result = devmode_export_setting_md(fp, depth, setting->entries[i]);
		if (result != FR_OK) return result;
	}
	return FR_OK;
}

int16_t devmode_export_settings_tree_md(void) {
	FIL fp;
	int16_t result;

	result = f_open_far(&fp, s_devmode_settings_tree_md, FA_WRITE | FA_CREATE_ALWAYS);
	if (result != FR_OK) return result;

	result = devmode_export_setting_category_md(&fp, 0, &settings_root);
	f_close(&fp);
	if (result != FR_OK) return result;

	return FR_OK;
}

#endif /* CONFIG_ENABLE_DEV_MODE */
