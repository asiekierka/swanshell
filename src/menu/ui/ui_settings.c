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
#include <string.h>
#include <wonderful.h>
#include <ws.h>
#include <nilefs.h>
#include <ws/keypad.h>
#include <ws/memory.h>
#include <ws/system.h>
#include "bitmap.h"
#include "lang_gen.h"
#include "settings.h"
#include "strings.h"
#include "ui.h"
#include "ui/theme.h"
#include "ui/ui_color_picker.h"
#include "ui/ui_dialog.h"
#include "ui_selector.h"
#include "ui_settings.h"
#include "lang.h"
#include "util/input.h"

typedef struct ui_settings_config {
    ui_selector_config_t config;
    const setting_category_t __far* category;
} ui_settings_config_t;

DEFINE_STRING_LOCAL(s_arrow, "→");

#define SETTINGS_X_OFFSET 4

static void ui_settings_draw(struct ui_selector_config *config, uint16_t offset, uint16_t y, uint16_t scroll_tick) {
    char buf[96];
    buf[0] = 0;

    ui_settings_config_t *sconfig = (ui_settings_config_t*) config;
    const setting_t __far* s = sconfig->category->entries[offset];

    if ((s->type == SETTING_TYPE_CATEGORY || s->type == SETTING_TYPE_ACTION) && !(s->flags & SETTING_FLAG_ACTION_NO_ARROW)) {
        strcpy(buf, s_arrow);
    } else if (s->type == SETTING_TYPE_FLAG) {
        strcpy(buf, lang_keys[(*s->flag.value & (1 << s->flag.bit)) ? s->flag.name_true : s->flag.name_false]);
    } else if (s->type == SETTING_TYPE_CHOICE_BYTE) {
        uint8_t value = *((uint8_t __far*) s->choice.value);
        s->choice.name((value >> s->choice.shift) & s->choice.mask, buf, sizeof(buf));
    } else if (s->type == SETTING_TYPE_COLOR) {
        snprintf(buf, sizeof(buf), s_color, *s->color.value & 0xFFF);
    }

    int right_side_x = screen_width - SETTINGS_X_OFFSET - bitmapfont_get_string_width(buf, screen_width - (SETTINGS_X_OFFSET * 2));
    bitmapfont_draw_string(&ui_bitmap, right_side_x, y, buf, screen_width - right_side_x);

    int left_max_width = right_side_x - SETTINGS_X_OFFSET - 1;
    bitmapfont_draw_string(&ui_bitmap, SETTINGS_X_OFFSET, y, lang_keys[s->name], left_max_width);
}

static bool ui_settings_can_select(struct ui_selector_config *config, uint16_t offset) {
    ui_settings_config_t *sconfig = (ui_settings_config_t*) config;
    const setting_t __far* s = sconfig->category->entries[offset];

    if (s->flags & SETTING_FLAG_COLOR_ONLY) {
        if (!ws_system_is_color_model()) {
            return false;
        }
    }

    return true;
}

typedef struct ui_settings_selector_config {
    ui_selector_config_t config;
    const setting_t __far* setting;
} ui_settings_selector_config_t;

static void ui_settings_selector_draw(struct ui_selector_config *config, uint16_t offset, uint16_t y, uint16_t scroll_tick) {
    char buf[96];

    ui_settings_selector_config_t *sconfig = (ui_settings_selector_config_t*) config;
    const setting_t __far* s = sconfig->setting;

    int x_offset = 4;

    buf[0] = 0;
    if (s->type == SETTING_TYPE_CHOICE_BYTE) {
        s->choice.name(offset + s->choice.min, buf, sizeof(buf));
    }

    bitmapfont_draw_string(&ui_bitmap, x_offset, y, buf, screen_width - x_offset);
}

static bool ui_settings_selector_can_select(struct ui_selector_config *config, uint16_t offset) {
    ui_settings_selector_config_t *sconfig = (ui_settings_selector_config_t*) config;
    const setting_t __far* s = sconfig->setting;

    if (s->type == SETTING_TYPE_CHOICE_BYTE) {
        if (s->choice.allowed && !s->choice.allowed(offset + s->choice.min)) {
            return false;
        }
    }

    return true;
}

uint16_t ui_settings_selector(const setting_t __far *setting, uint16_t prev_value) {
    ui_settings_selector_config_t config = {{0}, setting};

    config.config.style = UI_SELECTOR_STYLE_16;
    config.config.draw = ui_settings_selector_draw;
    config.config.can_select = ui_settings_selector_can_select;
    config.config.key_mask = WS_KEY_A | WS_KEY_B | WS_KEY_START;

    config.config.offset = prev_value - setting->choice.min;
    config.config.count = setting->choice.max + 1 - setting->choice.min;

reload_menu:
    ui_layout_bars_clear();
    ui_draw_titlebar(lang_keys[setting->name]);
    ui_show();

    while (true) {
        uint16_t keys_pressed = ui_selector(&config.config);

        if (keys_pressed == UI_SELECTOR_RELOAD_REQUESTED) {
        	ui_layout_bars_init();
            goto reload_menu;
        }

        if (keys_pressed & WS_KEY_A) {
            return setting->choice.min + config.config.offset;
        } else if (keys_pressed & (WS_KEY_B | WS_KEY_START)) {
            return prev_value;
        }
    }
}

void ui_settings(const setting_category_t __far* root_category) {
    ui_settings_config_t config = {{0}, root_category};
    bool reinit_ui = true;
    bool settings_may_changed = false;
    char info_str[25];

    ws_bank_t old_ram_bank = ws_bank_ram_get();
    uint8_t old_ram_flash = inportb(WS_CART_BANK_FLASH_PORT);

    uint16_t offset_category_stack[4];
    uint8_t offset_category_stack_pos = 0;

    config.config.style = UI_SELECTOR_STYLE_16;
    config.config.draw = ui_settings_draw;
    config.config.can_select = ui_settings_can_select;
    config.config.key_mask = WS_KEY_A | WS_KEY_B | WS_KEY_START | WS_KEY_Y1;
    config.config.info_str = info_str;

reload_menu:
    snprintf(info_str, sizeof(info_str) - 1, lang_keys[LK_SETTINGS_INFO],
        ws_system_get_model() == WS_MODEL_PCV2
        ? s_key_pcv2_view
        : (bitmap_rotation ? s_key_y1 : s_key_a));

    config.config.count = config.category->entry_count;

    if (reinit_ui) {
        ui_layout_bars_clear();
    }
    ui_draw_titlebar(lang_keys[config.category->name]);
    ui_show();

    reinit_ui = false;

    while (true) {
        uint16_t keys_pressed = ui_selector(&config.config);
        const setting_t __far* s = config.category->entries[config.config.offset];

        if (keys_pressed == UI_SELECTOR_RELOAD_REQUESTED) {
            reinit_ui = true;
            ui_layout_bars_init();
            goto reload_menu;
        }

        if (keys_pressed & WS_KEY_Y1) {
            if (s->help) {
                ui_layout_bars_clear();
                ui_selector_clear_selection(&config.config);

                ui_draw_titlebar(lang_keys[s->name]);
                ui_draw_statusbar(NULL);

                bitmapfont_set_active_font(font16_bitmap);
                bitmapfont_draw_string_box(&ui_bitmap, 2, 10, lang_keys[s->help], screen_width - 4, 0, 0);

                input_wait_any_key();

                reinit_ui = true;
                goto reload_menu;
            }
        }

        if (keys_pressed & WS_KEY_A) {
            bool reload_required = false;

            if (s->type == SETTING_TYPE_CATEGORY) {
                ui_selector_clear_selection(&config.config);

                config.category = s->category.value;
                offset_category_stack[offset_category_stack_pos++] = config.config.offset;
                config.config.offset = 0;
                reload_required = true;
            } else {
                settings_may_changed = true;

                if (s->type == SETTING_TYPE_FLAG) {
                    *s->flag.value ^= (1 << s->flag.bit);

                    if (s->name == LK_SETTINGS_DEV_FORCE_MONO) {
                        ui_init();
                        ui_layout_bars_init();
                        reload_required = true;
                        reinit_ui = true;
                    }
                } else if (s->type == SETTING_TYPE_CHOICE_BYTE) {
                    uint8_t __far* value_ptr = s->choice.value;
                    uint8_t value = (*value_ptr >> s->choice.shift) & s->choice.mask;
                    if (s->flags & SETTING_FLAG_CHOICE_LIST) {
                        value = ui_settings_selector(s, value);
                        reload_required = true;
                    } else {
                        for (int i = 0; i < s->choice.max; i++) {
                            value++;
                            if (value > s->choice.max)
                                value = s->choice.min;

                            if (!s->choice.allowed || s->choice.allowed(value)) {
                                break;
                            }
                        }
                    }

                    uint8_t vmask = s->choice.mask << s->choice.shift;
                    *value_ptr = (*value_ptr & ~vmask) | ((value << s->choice.shift) & vmask);

                    if (s->name == LK_SETTINGS_DISPLAY_ORIENTATION) {
                        ui_unload_wallpaper();
                        input_wait_clear();
                        reload_required = true;
                        reinit_ui = true;
                    }
                } else if (s->type == SETTING_TYPE_COLOR) {
                    bitmap_set_screen_force_horizontal(!ws_system_is_color_active());
                    ui_draw_titlebar(lang_keys[s->name]);
                    ui_selector_clear_selection(&config.config);
                    ui_color_picker(s->color.value);
                    bitmap_set_screen_force_horizontal(false);
                    reinit_ui = true;
                    reload_required = true;
                } else if (s->type == SETTING_TYPE_ACTION) {
                    ui_selector_clear_selection(&config.config);
                }
            }

            if (s->on_change) {
                s->on_change(s);
                // Required for "About" titlebar redraw
                reload_required = true;
                if (s->name == LK_SETTINGS_DISPLAY_ORIENTATION) {
                	// Requried for Display orientation
                 	ui_layout_bars_init();
                }
            }
            if (reload_required)
                goto reload_menu;
        }
        if (keys_pressed & WS_KEY_B) {
            if (config.category == root_category) {
                break;
            }
            if (config.category->parent) {
                ui_selector_clear_selection(&config.config);

                config.category = config.category->parent;
                if (offset_category_stack_pos)
                    config.config.offset = offset_category_stack[--offset_category_stack_pos];
                goto reload_menu;
            }
        }
        if (keys_pressed & WS_KEY_START) {
            break;
        }
    }

    if (settings_may_changed) {
        if (!ui_dialog_error_check(settings_save(), NULL, 0)) {
            ui_dialog_error_check(theme_save(), NULL, 0);
        }
    }
    ws_bank_ram_set(old_ram_bank);
    outportb(WS_CART_BANK_FLASH_PORT, old_ram_flash);

    ui_selector_clear_selection(&config.config);
}
