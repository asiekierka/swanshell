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

#include <stdio.h>
#include <string.h>
#include <ws/display.h>
#include <ws/memory.h>
#include <ws/system.h>

#include "cart/status.h"
#include "lang_gen.h"
#include "main.h"
#include "settings.h"
#include "lang.h"
#include "strings.h"
#include "ui/bitmap.h"
#include "ui/theme.h"
#include "ui/ui.h"
#include "ui/ui_about.h"
#include "ui/ui_dialog.h"
#include "ui/ui_popup_dialog.h"
#include "ui/ui_popup_list.h"
#include "ui/ui_rtc_clock.h"

#define NO_HELP 0

DEFINE_STRING_LOCAL(s_file_show_hidden_key, "FileShowHidden");
DEFINE_STRING_LOCAL(s_file_show_save_key, "FileShowSave");
DEFINE_STRING_LOCAL(s_file_sort_order_key, "FileSortOrder");
DEFINE_STRING_LOCAL(s_file_initial_path_key, "FileInitialPath");
DEFINE_STRING_LOCAL(s_file_view_key, "FileView");
DEFINE_STRING_LOCAL(s_file_hide_icons_key, "FileHideIcons");
DEFINE_STRING_LOCAL(s_program_fast_sram_key, "ProgFastSRAM");
DEFINE_STRING_LOCAL(s_program_verify_saves_key, "ProgVerifySave");
DEFINE_STRING_LOCAL(s_program_fx_bios_key, "ProgFxCmptBios");
DEFINE_STRING_LOCAL(s_force_mono_key, "ForceMono");
DEFINE_STRING_LOCAL(s_cart_mcu_spi_speed_key, "CartMcuSpiSpeed");
DEFINE_STRING_LOCAL(s_display_orientation_key, "DispOrient");
DEFINE_STRING_LOCAL(s_language, "Language");
DEFINE_STRING_LOCAL(s_text_reader_font_key, "TextReaderFont");
DEFINE_STRING_LOCAL(s_scroll_long_names_key, "FileScrollLong");
DEFINE_STRING_LOCAL(s_joy_repeat_first, "JoyRepeatFirst");
DEFINE_STRING_LOCAL(s_joy_repeat_next, "JoyRepeatNext");
DEFINE_STRING_LOCAL(s_music_loop_key, "MusPlayLoop");
DEFINE_STRING_LOCAL(s_music_order_key, "MusPlayOrder");

settings_t settings;

static const setting_category_t __far settings_system;
static const setting_category_t __far settings_interface;
static const setting_category_t __far settings_theme;
extern const setting_category_t __far settings_devmode;

static const setting_t __far setting_file_show_hidden = {
    s_file_show_hidden_key,
    LK_SETTINGS_FILE_SHOW_HIDDEN_KEY,
    LK_SETTINGS_FILE_SHOW_HIDDEN_HELP,
    SETTING_TYPE_FLAG,
    0,
    .flag = {
        &(ws_ptr_far_static_cast(&settings)->file_flags),
        SETTING_FILE_SHOW_HIDDEN_SHIFT,
        LK_NO, LK_YES
    }
};

static const setting_t __far setting_file_show_saves = {
    s_file_show_save_key,
    LK_SETTINGS_FILE_SHOW_SAVES_KEY,
    LK_SETTINGS_FILE_SHOW_SAVES_HELP,
    SETTING_TYPE_FLAG,
    0,
    .flag = {
        &(ws_ptr_far_static_cast(&settings)->file_flags),
        SETTING_FILE_SHOW_SAVES_SHIFT,
        LK_NO, LK_YES
    }
};

static const setting_t __far setting_file_hide_icons = {
    s_file_hide_icons_key,
    LK_SETTINGS_FILE_HIDE_ICONS_KEY,
    LK_SETTINGS_FILE_HIDE_ICONS_HELP,
    SETTING_TYPE_FLAG,
    0,
    .flag = {
        &(ws_ptr_far_static_cast(&settings)->file_flags),
        SETTING_FILE_HIDE_ICONS_SHIFT,
        LK_NO, LK_YES
    }
};

static const uint16_t __wf_rom settings_file_sort_order_name_table[] = {
    LK_SETTINGS_FILE_SORT_FILESYSTEM,
    LK_SETTINGS_FILE_SORT_NAME_ASC,
    LK_SETTINGS_FILE_SORT_NAME_DESC,
    LK_SETTINGS_FILE_SORT_DATE_ASC,
    LK_SETTINGS_FILE_SORT_DATE_DESC,
    LK_SETTINGS_FILE_SORT_SIZE_ASC,
    LK_SETTINGS_FILE_SORT_SIZE_DESC
};

static void settings_file_sort_order_name(uint16_t value, char *buf, int buf_len) {
    strncpy(buf, lang_keys[settings_file_sort_order_name_table[value % 7]], buf_len);
}

static const setting_t __far setting_file_sort_order = {
    s_file_sort_order_key,
    LK_SETTINGS_FILE_SORT_KEY,
    LK_SETTINGS_FILE_SORT_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_NAMED,
    NULL,
    .choice = {
        &(ws_ptr_far_static_cast(&settings)->file_sort),
        0, 6,
        0, 0xFF,
        NULL,
        settings_file_sort_order_name
    }
};

static const setting_t __far setting_file_initial_path = {
    s_file_initial_path_key,
    LK_SETTINGS_FILE_OPEN_DIRECTORY_KEY,
    LK_SETTINGS_FILE_OPEN_DIRECTORY_HELP,
    SETTING_TYPE_FLAG,
    0,
    .flag = {
        &(ws_ptr_far_static_cast(&settings)->file_flags),
        SETTING_FILE_OPEN_LAST_DIRECTORY_SHIFT,
        LK_SETTINGS_FILE_OPEN_ROOT_DIRECTORY, LK_SETTINGS_FILE_OPEN_LAST_DIRECTORY
    }
};

static const uint16_t __wf_rom settings_file_view_name_table[] = {
    LK_SETTINGS_FILE_VIEW_LARGE,
    LK_SETTINGS_FILE_VIEW_SMALL
};

static void settings_file_view_name(uint16_t value, char *buf, int buf_len) {
    strncpy(buf, lang_keys[settings_file_view_name_table[value & 1]], buf_len);
}

static const setting_t __far setting_file_view = {
    s_file_view_key,
    LK_SETTINGS_FILE_VIEW_KEY,
    LK_SETTINGS_FILE_VIEW_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_NAMED,
    NULL,
    .choice = {
        &(ws_ptr_far_static_cast(&settings)->file_view),
        0, 1,
        0, 0xFF,
        NULL,
        settings_file_view_name
    }
};

static const setting_t __far setting_scroll_long_names = {
    s_scroll_long_names_key,
    LK_SETTINGS_SCROLL_LONG_NAMES_KEY,
    LK_SETTINGS_SCROLL_LONG_NAMES_HELP,
    SETTING_TYPE_FLAG,
    0,
    NULL,
    .flag = {
        &(ws_ptr_far_static_cast(&settings)->file_flags),
        SETTING_FILE_SCROLL_LONG_NAMES_SHIFT,
        LK_NO,
        LK_YES
    }
};

static const setting_category_t __far settings_file = {
    LK_SETTINGS_FILE_KEY,
    NO_HELP,
    &settings_interface,
    7,
    {
        &setting_file_view,
        &setting_file_sort_order,
        &setting_file_initial_path,
        &setting_scroll_long_names,
        &setting_file_show_saves,
        &setting_file_show_hidden,
        &setting_file_hide_icons
    }
};

static const setting_t __far setting_file = {
    NULL,
    LK_SETTINGS_FILE_KEY,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_file }
};

static const uint16_t __wf_rom settings_music_loop_name_table[] = {
	LK_SETTINGS_MUSIC_LOOP_NONE,
	LK_SETTINGS_MUSIC_PLAYLIST,
	LK_SETTINGS_MUSIC_TRACK
};

static void settings_music_loop_name(uint16_t value, char *buf, int buf_len) {
    strncpy(buf, lang_keys[settings_music_loop_name_table[value & 3]], buf_len);
}

static const setting_t __far setting_music_loop = {
    s_music_loop_key,
    LK_SETTINGS_MUSIC_LOOP,
    NO_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_NAMED,
    NULL,
    .choice = {
        &(ws_ptr_far_static_cast(&settings)->musplay),
        0, 2,
        SETTING_MUSIC_LOOP_SHIFT, SETTING_MUSIC_LOOP_MASK,
        NULL,
        settings_music_loop_name
    }
};

static const uint16_t __wf_rom settings_music_order_name_table[] = {
	LK_SETTINGS_MUSIC_PLAYLIST,
	LK_SETTINGS_MUSIC_SHUFFLE
};

static void settings_music_order_name(uint16_t value, char *buf, int buf_len) {
    strncpy(buf, lang_keys[settings_music_order_name_table[value & 3]], buf_len);
}

static const setting_t __far setting_music_order = {
    s_music_order_key,
    LK_SETTINGS_MUSIC_PLAYBACK_ORDER,
    LK_SETTINGS_MUSIC_PLAYBACK_ORDER_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_NAMED,
    NULL,
    .choice = {
        &(ws_ptr_far_static_cast(&settings)->musplay),
        0, 1,
        SETTING_MUSIC_ORDER_SHIFT, SETTING_MUSIC_ORDER_MASK,
        NULL,
        settings_music_order_name
    }
};

static const setting_category_t __far settings_music = {
    LK_SETTINGS_MUSIC,
    NO_HELP,
    &settings_interface,
    2,
    {
        &setting_music_loop,
        &setting_music_order
    }
};

static const setting_t __far setting_music = {
    NULL,
    LK_SETTINGS_MUSIC,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_music }
};

static const uint16_t __wf_rom settings_display_orientation_table[] = {
    LK_SETTINGS_DISPLAY_ORIENTATION_AUTO,
    LK_SETTINGS_DISPLAY_ORIENTATION_HORIZONTAL,
    LK_SETTINGS_DISPLAY_ORIENTATION_VERTICAL
};

static void settings_display_orientation_name(uint16_t value, char *buf, int buf_len) {
    strncpy(buf, lang_keys[settings_display_orientation_table[value]], buf_len);
}

static void settings_display_orientation_on_change(const setting_t __far *set) {
    if (settings.display_orientation > SETTING_DISPLAY_ORIENTATION_AUTO) {
        bitmap_set_screen_rotation(settings.display_orientation == SETTING_DISPLAY_ORIENTATION_VERTICAL);
    }
    cart_status_set_orientation_auto(settings.display_orientation == SETTING_DISPLAY_ORIENTATION_AUTO);
}

static const setting_t __far setting_display_orientation = {
    s_display_orientation_key,
    LK_SETTINGS_DISPLAY_ORIENTATION,
    LK_SETTINGS_DISPLAY_ORIENTATION_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_LIST | SETTING_FLAG_CHOICE_NAMED,
    settings_display_orientation_on_change,
    .choice = {
        &(ws_ptr_far_static_cast(&settings)->display_orientation),
        0, 2,
        0, 0xFF,
        NULL,
        settings_display_orientation_name
    }
};

#define LANGUAGE_COUNT 8

static const uint16_t __wf_rom settings_language_name_table[] = {
    LK_LANG_EN,
    LK_LANG_PL,
    LK_LANG_DE,
    LK_LANG_FR,
    LK_LANG_ES,
    LK_LANG_ZH_HANS,
    LK_LANG_JA,
    LK_LANG_IT
};

static const void __far* __far settings_language_table[] = {
    lang_keys_en,
    lang_keys_pl,
    lang_keys_de,
    lang_keys_fr,
    lang_keys_es,
    lang_keys_zh_Hans,
    lang_keys_ja,
    lang_keys_it
};

void settings_language_update(void) {
    lang_keys = settings_language_table[settings.language];
}

static void settings_language_on_change(const setting_t __far *set) {
    settings_language_update();
}

static void settings_language_name(uint16_t value, char *buf, int buf_len) {
    strncpy(buf, lang_keys[settings_language_name_table[value % LANGUAGE_COUNT]], buf_len);
}

const setting_t __far setting_language = {
    s_language,
    LK_SETTINGS_LANGUAGE_KEY,
    NO_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_LIST | SETTING_FLAG_CHOICE_NAMED,
    settings_language_on_change,
    .choice = {
        &(ws_ptr_far_static_cast(&settings)->language),
        0, LANGUAGE_COUNT - 1,
        0, 0xFF,
        NULL,
        settings_language_name
    }
};

static const setting_t __far setting_program_fast_sram = {
    s_program_fast_sram_key,
    LK_SETTINGS_PROG_SRAM_OVERCLOCK,
    LK_SETTINGS_PROG_SRAM_OVERCLOCK_HELP,
    SETTING_TYPE_FLAG,
    0,
    .flag = {
        &(ws_ptr_far_static_cast(&settings)->prog.flags),
        SETTING_PROG_FLAG_SRAM_OVERCLOCK_SHIFT,
        LK_NO, LK_YES
    }
};

static const setting_t __far setting_program_verify_saves = {
    s_program_verify_saves_key,
    LK_SETTINGS_PROG_VERIFY_SAVES,
    LK_SETTINGS_PROG_VERIFY_SAVES_HELP,
    SETTING_TYPE_FLAG,
    0,
    .flag = {
        &(ws_ptr_far_static_cast(&settings)->file_flags),
        SETTING_FILE_VERIFY_SAVES_SHIFT,
        LK_NO, LK_YES
    }
};

static const setting_t __far setting_program_fx_bios = {
    s_program_fx_bios_key,
    LK_SETTINGS_PROG_FX_BIOS,
    LK_SETTINGS_PROG_FX_BIOS_HELP,
    SETTING_TYPE_FLAG,
    0,
    .flag = {
        &(ws_ptr_far_static_cast(&settings)->prog.flags),
        SETTING_PROG_FLAG_FX_COMPATIBLE_BIOS_SHIFT,
        LK_ATHENABIOS_SUFFIX_NATIVE, LK_ATHENABIOS_SUFFIX_COMPATIBLE
    }
};

static const uint16_t __wf_rom settings_spi_speed_table[] = {
    LK_SETTINGS_CART_MCU_SPI_SPEED_384KHZ,
    LK_SETTINGS_CART_MCU_SPI_SPEED_6MHZ,
    LK_SETTINGS_CART_MCU_SPI_SPEED_24MHZ
};

static void settings_spi_speed_name(uint16_t value, char *buf, int buf_len) {
    strncpy(buf, lang_keys[settings_spi_speed_table[value]], buf_len);
}

static const setting_t __far setting_cart_mcu_spi_speed = {
    s_cart_mcu_spi_speed_key,
    LK_SETTINGS_CART_MCU_SPI_SPEED,
    LK_SETTINGS_CART_MCU_SPI_SPEED_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_NAMED,
    .choice = {
        &(ws_ptr_far_static_cast(&settings)->mcu_spi_speed),
        0, SETTING_MCU_SPI_SPEED_COUNT - 1,
        0, 0xFF,
        NULL,
        settings_spi_speed_name
    }
};

static void setting_cart_set_rtc_time_action(const setting_t __far *set) {
    bitmap_set_screen_force_horizontal(true);
    int16_t result = ui_rtc_clock();
    bitmap_set_screen_force_horizontal(false);
    ui_layout_bars_clear();
    ui_dialog_error_check(result, lang_keys[LK_SETTINGS_CART_SET_RTC_TIME], 0);
}

static const setting_t __far setting_cart_set_rtc_time = {
    NULL,
    LK_SETTINGS_CART_SET_RTC_TIME,
    NO_HELP,
    SETTING_TYPE_ACTION,
    0,
    setting_cart_set_rtc_time_action
};

void setting_factory_reset_action(const setting_t __far *set) {
    ui_popup_dialog_config_t dlg = {0};

    dlg.title = lang_keys[LK_SETTINGS_FACTORY_RESET];
    dlg.description = lang_keys[LK_SETTINGS_FACTORY_RESET_WARNING];
    dlg.buttons[0] = LK_YES;
    dlg.buttons[1] = LK_NO;

    ui_popup_dialog_draw(&dlg);
    ui_show();

    if (ui_popup_dialog_action(&dlg, 1) == 0) {
        factory_reset();
    }
}

static const setting_t __far setting_force_mono = {
    s_force_mono_key,
    LK_SETTINGS_DEV_FORCE_MONO,
    LK_SETTINGS_DEV_FORCE_MONO_HELP,
    SETTING_TYPE_FLAG,
    0,
    .flag = {
        &(ws_ptr_far_static_cast(&settings)->file_flags),
        SETTING_DEV_FORCE_MONO_SHIFT,
        LK_NO, LK_YES
    }
};

static const setting_t __far setting_factory_reset = {
    NULL,
    LK_SETTINGS_FACTORY_RESET,
    LK_SETTINGS_FACTORY_RESET_HELP,
    SETTING_TYPE_ACTION,
    0,
    setting_factory_reset_action
};

#ifdef CONFIG_ENABLE_DEV_MODE
static const setting_t __far setting_devmode = {
    NULL,
    LK_SETTINGS_DEVMODE,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_devmode }
};
#endif

const setting_category_t __far settings_sys_advanced = {
    LK_SETTINGS_ADVANCED_KEY,
    NO_HELP,
    &settings_system,
    5
#ifdef CONFIG_ENABLE_DEV_MODE
	+ 1
#endif
    ,
    {
        &setting_program_fast_sram,
        &setting_cart_mcu_spi_speed,
        &setting_program_fx_bios,
        &setting_force_mono,
#ifdef CONFIG_ENABLE_DEV_MODE
		&setting_devmode,
#endif
        &setting_factory_reset
    }
};

static const setting_t __far setting_sys_advanced = {
    NULL,
    LK_SETTINGS_ADVANCED_KEY,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_sys_advanced }
};

static const setting_category_t __far settings_system = {
    LK_SETTINGS_SYSTEM_KEY,
    NO_HELP,
    &settings_root,
    3,
    {
        &setting_program_verify_saves,
        &setting_cart_set_rtc_time,
        &setting_sys_advanced
    }
};

static const setting_t __far setting_system = {
    NULL,
    LK_SETTINGS_SYSTEM_KEY,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_system }
};

static void settings_theme_bar_on_change(const setting_t __far *set) {
    ui_layout_bars_init();
    ui_init_palettes();
}

static void settings_theme_color_on_change(const setting_t __far *set) {
    ui_init_palettes();
}

static void setting_theme_reset_colors_action(const setting_t __far *set) {
    ui_popup_list_config_t lst;
    memset(&lst, 0, sizeof(ui_popup_list_config_t));
    lst.option[0] = lang_keys[LK_SETTINGS_THEME_LIGHT];
    lst.option[1] = lang_keys[LK_SETTINGS_THEME_DARK];

    int result = ui_popup_list(&lst);
    theme_set_mono_dark_mode(result != 0);
    switch (result) {
    case 0: {
        THEME_MEM_HEADER(WS_SRAM_SEGMENT)->background_color = 0xFFF;
        THEME_MEM_HEADER(WS_SRAM_SEGMENT)->dialog_color = 0xFFF;
        THEME_MEM_HEADER(WS_SRAM_SEGMENT)->foreground_color = 0x000;
    } break;
    case 1: {
        THEME_MEM_HEADER(WS_SRAM_SEGMENT)->background_color = 0x000;
        THEME_MEM_HEADER(WS_SRAM_SEGMENT)->dialog_color = 0x000;
        THEME_MEM_HEADER(WS_SRAM_SEGMENT)->foreground_color = 0xFFF;
    } break;
    }

    ui_init_palettes();
}

static const setting_t __far setting_theme_reset_colors = {
    NULL,
    LK_SETTINGS_THEME_RESET_COLORS,
    LK_SETTINGS_THEME_RESET_COLORS_HELP,
    SETTING_TYPE_ACTION,
    0,
    setting_theme_reset_colors_action
};

static void settings_theme_selection_translucency_on_change(const setting_t __far *set) {
	ui_layout_bars_clear_palettes();
	ui_unload_wallpaper();
    ui_init_palettes();
}

static void settings_selection_transparency_name(uint16_t value, char *buf, int buf_len) {
    uint16_t value_pct = ((16 - value) * 100) >> 4;
    snprintf(buf, buf_len, s_percent_tpl, value_pct);
}

static const setting_t __far setting_theme_selection_translucency = {
    NULL,
    LK_SETTINGS_THEME_SELECTION_TRANSPARENCY,
    LK_SETTINGS_THEME_SELECTION_TRANSPARENCY_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_LIST,
    settings_theme_selection_translucency_on_change,
    .choice = {
    	&(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->selection_translucency),
        0, 16,
        0, 0xFF,
        NULL,
        settings_selection_transparency_name
    }
};


static const setting_t __far setting_theme_background_color = {
    NULL,
    LK_SETTINGS_THEME_BACKGROUND_COLOR,
    LK_SETTINGS_THEME_BACKGROUND_COLOR_HELP,
    SETTING_TYPE_COLOR,
    0,
    settings_theme_color_on_change,
    .color = { &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->background_color) }
};

static const setting_t __far setting_theme_foreground_color = {
    NULL,
    LK_SETTINGS_THEME_FOREGROUND_COLOR,
    LK_SETTINGS_THEME_FOREGROUND_COLOR_HELP,
    SETTING_TYPE_COLOR,
    0,
    settings_theme_color_on_change,
    .color = { &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->foreground_color) }
};

static const setting_t __far setting_theme_dialog_color = {
    NULL,
    LK_SETTINGS_THEME_DIALOG_COLOR,
    LK_SETTINGS_THEME_DIALOG_COLOR_HELP,
    SETTING_TYPE_COLOR,
    0,
    settings_theme_color_on_change,
    .color = { &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->dialog_color) }
};

/* static const setting_t __far setting_theme_accent_color = {
    NULL,
    LK_SETTINGS_THEME_ACCENT_COLOR,
    LK_SETTINGS_THEME_ACCENT_COLOR_HELP,
    SETTING_TYPE_COLOR,
    0,
    settings_theme_color_on_change,
    .color = { &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->accent_color) }
    }; */

static const setting_t __far setting_txtview_font_size = {
    s_text_reader_font_key,
    LK_SETTINGS_TEXT_READER_FONT_SIZE_KEY,
    LK_SETTINGS_TEXT_READER_FONT_SIZE_HELP,
    SETTING_TYPE_FLAG,
    0,
    NULL,
    .flag = {
        &(ws_ptr_far_static_cast(&settings)->file_flags),
        SETTING_FILE_TEXT_READER_SMALL_SHIFT,
        LK_SETTINGS_FONT_SIZE_LARGE,
        LK_SETTINGS_FONT_SIZE_SMALL
    }
};

static void setting_theme_diable_wallpaper_action(const setting_t __far *set) {
    ui_popup_list_config_t lst;
    memset(&lst, 0, sizeof(ui_popup_list_config_t));
    lst.option[0] = lang_keys[LK_WALLPAPER_SHARED];
    lst.option[1] = lang_keys[LK_WALLPAPER_HORIZONTAL];
    lst.option[2] = lang_keys[LK_WALLPAPER_VERTICAL];

    uint16_t feature = 0;
    int result = ui_popup_list(&lst);
    switch (result) {
    case 0: feature = THEME_FEATURE_WALLPAPER_SHARED; break;
    case 1: feature = THEME_FEATURE_WALLPAPER_HORIZONTAL; break;
    case 2: feature = THEME_FEATURE_WALLPAPER_VERTICAL; break;
    }

    if (feature) {
        theme_remove_wallpaper(feature);
        ui_unload_wallpaper();
        ui_show();
    }
}

static const setting_t __far setting_theme_disable_wallpaper = {
    NULL,
    LK_SETTINGS_THEME_DISABLE_WALLPAPER,
    LK_SETTINGS_THEME_DISABLE_WALLPAPER_HELP,
    SETTING_TYPE_ACTION,
    0,
    setting_theme_diable_wallpaper_action
};

static const uint16_t __wf_rom settings_theme_bar_style_name_table[] = {
    LK_SETTINGS_THEME_BAR_STYLE_SOLID,
    LK_SETTINGS_THEME_BAR_STYLE_TRANSPARENT,
    LK_SETTINGS_THEME_BAR_STYLE_GRADIENT_LR,
    LK_SETTINGS_THEME_BAR_STYLE_GRADIENT_UD
};

static void settings_theme_bar_style_name(uint16_t value, char *buf, int buf_len) {
    strncpy(buf, lang_keys[settings_theme_bar_style_name_table[value & 3]], buf_len);
}

static const setting_t __far setting_theme_tbar_style = {
    NULL,
    LK_SETTINGS_THEME_BAR_STYLE,
    LK_SETTINGS_THEME_BAR_STYLE_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_LIST | SETTING_FLAG_CHOICE_NAMED,
    settings_theme_bar_on_change,
    .choice = {
        &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->tbar.background_col_a_high),
        0, 3,
        4, 0xF,
        NULL,
        settings_theme_bar_style_name
    }
};

static const setting_t __far setting_theme_tbar_background_color_a = {
    NULL,
    LK_SETTINGS_THEME_BACKGROUND_COLOR,
    LK_SETTINGS_THEME_BACKGROUND_COLOR_HELP,
    SETTING_TYPE_COLOR,
    0,
    settings_theme_color_on_change,
    .color = { &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->tbar.background_col_a) }
};

static const setting_t __far setting_theme_tbar_background_color_b = {
    NULL,
    LK_SETTINGS_THEME_BACKGROUND_COLOR_2,
    LK_SETTINGS_THEME_BACKGROUND_COLOR_2_HELP,
    SETTING_TYPE_COLOR,
    0,
    settings_theme_color_on_change,
    .color = { &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->tbar.background_col_b) }
};

static const setting_t __far setting_theme_tbar_foreground_color = {
    NULL,
    LK_SETTINGS_THEME_FOREGROUND_COLOR,
    LK_SETTINGS_THEME_FOREGROUND_COLOR_HELP,
    SETTING_TYPE_COLOR,
    0,
    settings_theme_color_on_change,
    .color = { &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->tbar.foreground_color) }
};

static void setting_theme_tbar_reset_colors_action(const setting_t __far *set) {
    theme_reset_bar(&THEME_MEM_HEADER(WS_SRAM_SEGMENT)->tbar);
    ui_init_palettes();
}

static const setting_t __far setting_theme_tbar_reset_colors = {
    NULL,
    LK_SETTINGS_THEME_RESET_COLORS,
    LK_SETTINGS_THEME_RESET_COLORS_HELP,
    SETTING_TYPE_ACTION,
    0,
    setting_theme_tbar_reset_colors_action
};

static const setting_category_t __far settings_theme_tbar = {
    LK_SETTINGS_THEME_TBAR_KEY,
    NO_HELP,
    &settings_theme,
    5,
    {
        &setting_theme_tbar_style,
        &setting_theme_tbar_background_color_a,
        &setting_theme_tbar_background_color_b,
        &setting_theme_tbar_foreground_color,
        &setting_theme_tbar_reset_colors
    }
};

static const setting_t __far setting_theme_tbar = {
    NULL,
    LK_SETTINGS_THEME_TBAR_KEY,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_theme_tbar }
};

static const setting_t __far setting_theme_bbar_style = {
    NULL,
    LK_SETTINGS_THEME_BAR_STYLE,
    LK_SETTINGS_THEME_BAR_STYLE_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_LIST,
    settings_theme_bar_on_change,
    .choice = {
        &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->bbar.background_col_a_high),
        0, 3,
        4, 0xF,
        NULL,
        settings_theme_bar_style_name
    }
};

static const setting_t __far setting_theme_bbar_background_color_a = {
    NULL,
    LK_SETTINGS_THEME_BACKGROUND_COLOR,
    LK_SETTINGS_THEME_BACKGROUND_COLOR_HELP,
    SETTING_TYPE_COLOR,
    0,
    settings_theme_color_on_change,
    .color = { &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->bbar.background_col_a) }
};

static const setting_t __far setting_theme_bbar_background_color_b = {
    NULL,
    LK_SETTINGS_THEME_BACKGROUND_COLOR_2,
    LK_SETTINGS_THEME_BACKGROUND_COLOR_2_HELP,
    SETTING_TYPE_COLOR,
    0,
    settings_theme_color_on_change,
    .color = { &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->bbar.background_col_b) }
};

static const setting_t __far setting_theme_bbar_foreground_color = {
    NULL,
    LK_SETTINGS_THEME_FOREGROUND_COLOR,
    LK_SETTINGS_THEME_FOREGROUND_COLOR_HELP,
    SETTING_TYPE_COLOR,
    0,
    settings_theme_color_on_change,
    .color = { &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->bbar.foreground_color) }
};

static void setting_theme_bbar_reset_colors_action(const setting_t __far *set) {
    theme_reset_bar(&THEME_MEM_HEADER(WS_SRAM_SEGMENT)->bbar);
    ui_init_palettes();
}

static const setting_t __far setting_theme_bbar_reset_colors = {
    NULL,
    LK_SETTINGS_THEME_RESET_COLORS,
    NO_HELP,
    SETTING_TYPE_ACTION,
    0,
    setting_theme_bbar_reset_colors_action
};

static const setting_category_t __far settings_theme_bbar = {
    LK_SETTINGS_THEME_BBAR_KEY,
    NO_HELP,
    &settings_theme,
    5,
    {
        &setting_theme_bbar_style,
        &setting_theme_bbar_background_color_a,
        &setting_theme_bbar_background_color_b,
        &setting_theme_bbar_foreground_color,
        &setting_theme_bbar_reset_colors
    }
};

static const setting_t __far setting_theme_bbar = {
    NULL,
    LK_SETTINGS_THEME_BBAR_KEY,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_theme_bbar }
};

static const setting_t __far setting_theme_mono_dark_mode = {
    NULL,
    LK_SETTINGS_THEME_DARK_MODE,
    LK_SETTINGS_THEME_DARK_MODE_HELP,
    SETTING_TYPE_FLAG,
    0,
    settings_theme_color_on_change,
    .flag = {
        (uint8_t __far*) &(THEME_MEM_HEADER(WS_SRAM_SEGMENT)->features),
        3,
        LK_SETTINGS_THEME_LIGHT, LK_SETTINGS_THEME_DARK
    }
};

static const setting_category_t __far settings_theme_mono = {
    LK_SETTINGS_THEME_MONO,
    NO_HELP,
    &settings_theme,
    1,
    {
        &setting_theme_mono_dark_mode
    }
};

static const setting_t __far setting_theme_mono = {
    NULL,
    LK_SETTINGS_THEME_MONO,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_theme_mono }
};

static const setting_category_t __far settings_theme_color = {
    LK_SETTINGS_THEME_COLOR,
    NO_HELP,
    &settings_theme,
    5,
    {
        &setting_theme_disable_wallpaper,
        &setting_theme_background_color,
        &setting_theme_dialog_color,
        &setting_theme_foreground_color,
        &setting_theme_selection_translucency
    }
};

static const setting_t __far setting_theme_color = {
    NULL,
    LK_SETTINGS_THEME_COLOR,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_theme_color }
};

static const setting_category_t __far settings_theme = {
    LK_SETTINGS_THEME_KEY,
    NO_HELP,
    &settings_interface,
    5,
    {
        &setting_theme_reset_colors,
        &setting_theme_mono,
        &setting_theme_color,
        &setting_theme_tbar,
        &setting_theme_bbar
    }
};

static void settings_theme_open(const setting_t __far *set) {
    outportb(WS_CART_BANK_FLASH_PORT, WS_CART_BANK_FLASH_ENABLE);
    ws_bank_ram_set(theme_get_bank());
}

static const setting_t __far setting_theme = {
    NULL,
    LK_SETTINGS_THEME_KEY,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    settings_theme_open,
    .category = { &settings_theme }
};

// TODO: Implement friendlier configuration method for repeat delay/rate
static void settings_ticks_name(uint16_t value, char *buf, int buf_len) {
    uint16_t value_ms = ((value * 53) >> 2);
    value_ms = ((value_ms + 4) / 5) * 5;

    snprintf(buf, buf_len, s_milliseconds_tpl, value_ms);
}

static const setting_t __far setting_repeat_delay = {
    s_joy_repeat_first,
    LK_SETTINGS_CONTROLS_REPEAT_DELAY,
    LK_SETTINGS_CONTROLS_REPEAT_DELAY_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_LIST,
    NULL,
    .choice = {
        &(ws_ptr_far_static_cast(&settings)->joy_repeat_first_ticks),
        9, 37,
        0, 0xFF,
        NULL,
        settings_ticks_name
    }
};

static const setting_t __far setting_repeat_next_delay = {
    s_joy_repeat_next,
    LK_SETTINGS_CONTROLS_REPEAT_RATE,
    LK_SETTINGS_CONTROLS_REPEAT_RATE_HELP,
    SETTING_TYPE_CHOICE_BYTE,
    SETTING_FLAG_CHOICE_LIST,
    NULL,
    .choice = {
        &(ws_ptr_far_static_cast(&settings)->joy_repeat_next_ticks),
        5, 36,
        0, 0xFF,
        NULL,
        settings_ticks_name
    }
};

static const setting_category_t __far settings_controls = {
    LK_SETTINGS_CONTROLS_KEY,
    NO_HELP,
    &settings_root,
    2,
    {
        &setting_repeat_delay,
        &setting_repeat_next_delay
    }
};

static const setting_t __far setting_controls = {
    NULL,
    LK_SETTINGS_CONTROLS_KEY,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_controls }
};

static void setting_about_action(const setting_t __far *set) {
    ui_about();
    ui_layout_bars_clear();
}

static const setting_t __far setting_about = {
    NULL,
    LK_SETTINGS_ABOUT,
    NO_HELP,
    SETTING_TYPE_ACTION,
    SETTING_FLAG_ACTION_NO_ARROW,
    setting_about_action
};

static void setting_about_cartridge_action(const setting_t __far *set) {
    ui_about_cartridge();
    ui_layout_bars_clear();
}

static const setting_t __far setting_about_cartridge = {
    NULL,
    LK_SETTINGS_SYS_INFO_MY_CARTRIDGE,
    NO_HELP,
    SETTING_TYPE_ACTION,
    SETTING_FLAG_ACTION_NO_ARROW,
    setting_about_cartridge_action
};

static const setting_category_t __far settings_sys_info = {
    LK_SETTINGS_SYS_INFO,
    NO_HELP,
    &settings_root,
    2,
    {
        &setting_about_cartridge,
        &setting_about
    }
};

static const setting_t __far setting_sys_info = {
    NULL,
    LK_SETTINGS_SYS_INFO,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_sys_info }
};

static const setting_category_t __far settings_interface = {
    LK_SETTINGS_INTERFACE_KEY,
    NO_HELP,
    &settings_root,
    5,
    {
        &setting_display_orientation,
        &setting_theme,
        &setting_file,
        &setting_music,
        &setting_txtview_font_size
    }
};

static const setting_t __far setting_interface = {
    NULL,
    LK_SETTINGS_INTERFACE_KEY,
    NO_HELP,
    SETTING_TYPE_CATEGORY,
    0,
    NULL,
    .category = { &settings_interface }
};

const setting_category_t __far settings_root = {
    LK_SETTINGS_KEY,
    NO_HELP,
    NULL,
    5,
    {
        &setting_interface,
        &setting_controls,
        &setting_system,
        &setting_sys_info,
        &setting_language
    }
};
