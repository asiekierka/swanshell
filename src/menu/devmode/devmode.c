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

#include <stddef.h>
#include <wonderful.h>
#include <ws.h>
#include "devmode.h"
#include "lang_gen.h"
#include "settings.h"
#include "ui/ui_dialog.h"
#define NO_HELP 0

void devmode_benchmark_bitmapfont_action(const setting_t __far *set) {
	devmode_benchmark_bitmapfont();
}

static const setting_t __far setting_devmode_benchmark_bitmapfont = {
    NULL,
    LK_DEVMODE_BENCHMARK_BITMAPFONT,
    NO_HELP,
    SETTING_TYPE_ACTION,
    0,
    devmode_benchmark_bitmapfont_action
};

void devmode_export_settings_tree_md_action(const setting_t __far *set) {
	ui_dialog_error_check(devmode_export_settings_tree_md(), NULL, 0);
}

static const setting_t __far setting_devmode_export_settings_tree_md = {
    NULL,
    LK_DEVMODE_EXPORT_SETTINGS_TREE_MD,
    NO_HELP,
    SETTING_TYPE_ACTION,
    0,
    devmode_export_settings_tree_md_action
};

extern const setting_category_t __far settings_sys_advanced;

const setting_category_t __far settings_devmode = {
    LK_SETTINGS_DEVMODE,
    NO_HELP,
    &settings_sys_advanced,
    2,
    {
    	&setting_devmode_benchmark_bitmapfont,
    	&setting_devmode_export_settings_tree_md
    }
};

#endif /* CONFIG_ENABLE_DEV_MODE */
