/**
 * Copyright (c) 2024, 2026 Adrian Siekierka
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

// WAV_BUFFER0, WAV_BUFFER1
#include "errors.h"
#include "filelist.h"
#include "launch/launch_router.h"
#include "plugin/vgm/vgm.h"
#include "settings.h"
#include "strings.h"
#include "ui/ui_settings.h"
#include "util/file.h"
#include "util/util.h"
#include "util/wav.h"
#include <nilefs/ff.h>
#include <ws/cart/rtc.h>
#include <ws/memory.h>
#include <ws/system.h>
#pragma GCC diagnostic ignored "-Wshift-count-overflow"

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <ws.h>
#include <nilefs.h>
#include "lang.h"
#include "plugin.h"
#include "../ui/ui.h"
#include "../util/input.h"
#include "../main.h"
#include "ui/bitmap.h"
#include "ui_musplay.h"

// 5 + 5 + 2 + 5 + 5 = 22
// 22 + 4 + 22 = 48
#define UI_MUS_DURATION_TEXT0_X 4
#define UI_MUS_DURATION_TEXT1_X (UI_MUS_DURATION_TEXT0_X + 22)
#define UI_MUS_DURATION_TEXT2_X (UI_MUS_DURATION_TEXT1_X + 4)
#define UI_MUS_DURATION_BAR_X 55
#define UI_MUS_DURATION_BAR_Y (screen_height - 18)
#define UI_MUS_DURATION_BAR_WIDTH (screen_width - 4 - UI_MUS_DURATION_BAR_X)
#define UI_MUS_DURATION_BAR_HEIGHT 6
#define UI_MUS_DURATION_TEXT_Y (UI_MUS_DURATION_BAR_Y - 1)

// 99:59
#define MAX_SECONDS_TOTAL 5999

static void seconds_to_buffer(uint16_t seconds, char *seconds_buffer) {
    seconds_buffer[4] = (seconds % 10) + '0';
    seconds_buffer[3] = ((seconds / 10) % 6) + '0';
    seconds_buffer[1] = ((seconds / 60) % 10) + '0';
    seconds_buffer[0] = (seconds / 600) + '0';
}

static int16_t ui_musplay_identify(FIL *fp, musplay_state_t *state) {
	unsigned int br;
	uint32_t magic;
    int16_t result = f_read(fp, &magic, 4, &br);
    if (result != FR_OK) {
    	return FR_OK;
    }
    f_lseek(fp, 0);
    if (magic == VGM_HEADER_MAGIC || ((uint16_t) magic) == 0x8B1F) {
    	state->type = UI_MUSPLAY_TYPE_VGM;
    } else if (magic == RIFF_CHUNK_RIFF) {
    	state->type = UI_MUSPLAY_TYPE_WAV;
    } else {
    	return ERR_FILE_FORMAT_INVALID;
    }
    return FR_OK;
}

#define MAX_GD3_TEXT_LEN 127
#define MAX_RIFF_TEXT_LEN 255

__attribute__((noinline))
static void print_gd3_metadata(uint16_t vgm_bank) {
    uint16_t old_bank = ws_bank_rom0_save(vgm_bank);
    uint16_t text16[MAX_GD3_TEXT_LEN+1];

    uint32_t gd3_offset = *((uint32_t __far*) MK_FP(WS_ROM0_SEGMENT, 0x0014));
    if (gd3_offset != 0) {
        gd3_offset += 0x20;

        const uint16_t __far* gd3_data = MK_FP(WS_ROM0_SEGMENT + ((gd3_offset & 0xFFF0) >> 4), (gd3_offset & 0xF));

        int x = 8;
        int y = 16;
        for (int i = 0; i < 8; i++) {
            ws_bank_rom0_set(vgm_bank + (gd3_offset >> 16));
            ws_bank_rom1_set(vgm_bank + (gd3_offset >> 16) + 1);

            int len = strlen_utf16(gd3_data);

            if (len > 0 && (i == 0 || i == 2 || i == 4 || i == 6)) {
                // Print text
                memcpy(text16, gd3_data, MIN(len, MAX_GD3_TEXT_LEN) * 2);
                text16[MIN(len, MAX_GD3_TEXT_LEN)] = 0;

                bitmapfont_set_active_font(i == 0 ? font16_bitmap : font8_bitmap);
                bitmapfont_draw_string_utf16(&ui_bitmap, x, y, text16, screen_width - x);
                y += i == 0 ? 16 : 12;
            }

            gd3_data += len + 1;
        }
    }

    ws_bank_rom0_set(old_bank);
}

typedef enum {
	RIFF_INFO_NAME,
	RIFF_INFO_ALBUM,
	RIFF_INFO_ARTIST,
	RIFF_INFO_COUNT
} riff_info_t;

__attribute__((noinline))
static int16_t print_riff_metadata(FIL *fp, uint32_t offset, int32_t size) {
    char text[MAX_RIFF_TEXT_LEN+1];
    uint32_t offsets[RIFF_INFO_COUNT], sizes[RIFF_INFO_COUNT];
    unsigned int br;

   	if (size <= 0) return FR_OK;

    int16_t result = f_lseek(fp, offset);
    if (result != FR_OK) return result;

    memset(sizes, 0, sizeof(sizes));
    while (size > 0) {
    	riff_chunk_header_t chunk;
     	result = f_read(fp, &chunk, sizeof(chunk), &br);
      	if (result != FR_OK) return result;

        riff_info_t info = RIFF_INFO_COUNT;
        switch (chunk.id) {
        case RIFF_CHUNK_INAM: info = RIFF_INFO_NAME; break;
        case RIFF_CHUNK_IART: info = RIFF_INFO_ARTIST; break;
        case RIFF_CHUNK_IPRD: info = RIFF_INFO_ALBUM; break;
        }
       	if (info < RIFF_INFO_COUNT) {
        	offsets[info] = f_tell(fp);
         	sizes[info] = chunk.size;
        }

        result = f_lseek(fp, f_tell(fp) + chunk.size);
       	if (result != FR_OK) return result;

        size -= chunk.size + sizeof(chunk);
    }

    int x = 8;
    int y = 16;
    for (int i = 0; i < RIFF_INFO_COUNT; i++) {
		if (sizes[i]) {
			result = f_lseek(fp, offsets[i]);
       		if (result != FR_OK) return result;

         	text[MAX_RIFF_TEXT_LEN] = 0;
          	result = f_read(fp, text, MIN(MAX_RIFF_TEXT_LEN, sizes[i]), &br);
      		if (result != FR_OK) return result;

			bitmapfont_set_active_font(i == 0 ? font16_bitmap : font8_bitmap);
			bitmapfont_draw_string(&ui_bitmap, x, y, text, screen_width - x);
			y += i == 0 ? 16 : 12;
		}
    }

    return FR_OK;
}

bool ui_musplay_matches(const FILINFO __far *f, const char __far *ext) {
	return ext && (!strcasecmp(ext, s_file_ext_vgm) || !strcasecmp(ext, s_file_ext_vgz) || !strcasecmp(ext, s_file_ext_wav));
}

static void ui_musplay_ui_clear(launch_router_context_t *ctx) {
	ui_layout_bars_clear();

	if (ctx->type == LAUNCH_ROUTER_TYPE_PSRAM) {
		ui_draw_titlebar(NULL);
	} else {
		ui_draw_titlebar_filename(ctx->file.path);
	}
}

static void ui_musplay_ui_draw1(FIL *fp, musplay_state_t *state) {
	ui_draw_statusbar(NULL);
    if (state->type == UI_MUSPLAY_TYPE_VGM) {
    	print_gd3_metadata(state->vgm.bank);
    } else if (state->type == UI_MUSPLAY_TYPE_WAV) {
    	print_riff_metadata(fp, state->wav.info_chunk_offset, state->wav.info_chunk_size);
    }

    // draw duration bar
    {
    	bitmapfont_set_active_font(font8_bitmap);
    	bitmap_rect_fill(&ui_bitmap,
	        UI_MUS_DURATION_BAR_X, UI_MUS_DURATION_BAR_Y,
	        UI_MUS_DURATION_BAR_WIDTH, UI_MUS_DURATION_BAR_HEIGHT,
	        BITMAP_COLOR_4BPP(MAINPAL_COLOR_BG_OPAQUE));
	    bitmap_rect_draw(&ui_bitmap,
	        UI_MUS_DURATION_BAR_X, UI_MUS_DURATION_BAR_Y,
	        UI_MUS_DURATION_BAR_WIDTH, UI_MUS_DURATION_BAR_HEIGHT,
	        BITMAP_COLOR_2BPP(MAINPAL_COLOR_FG), false);
    }
}

static void ui_musplay_ui_draw2(musplay_state_t *state, uint32_t seconds_last, uint32_t seconds_total, char *seconds_buffer) {
	// draw duration text
    {
		seconds_buffer[0] = '/';
		seconds_buffer[1] = 0;
		bitmapfont_draw_string(&ui_bitmap,
		    UI_MUS_DURATION_TEXT1_X, UI_MUS_DURATION_TEXT_Y,
		    seconds_buffer, 65535);

		seconds_buffer[2] = ':';
		seconds_buffer[5] = 0;
		seconds_to_buffer(seconds_last, seconds_buffer);

		bitmapfont_draw_string(&ui_bitmap,
		    UI_MUS_DURATION_TEXT0_X, UI_MUS_DURATION_TEXT_Y,
		    seconds_buffer, 65535);

		seconds_to_buffer(seconds_total, seconds_buffer);
		bitmapfont_draw_string(&ui_bitmap,
		    UI_MUS_DURATION_TEXT2_X, UI_MUS_DURATION_TEXT_Y,
		    seconds_buffer, 65535);
	}
}

int ui_musplay(launch_router_context_t *ctx) {
    char seconds_buffer[6];
    FIL fp;
    musplay_state_t state;

reopen_file:
	ui_musplay_ui_clear(ctx);
    ui_draw_statusbar(lang_keys[LK_UI_STATUS_LOADING]);

    int16_t result = FR_OK;
   	bool open_settings = false;
	bool reload_song = false;

    if (ctx->type == LAUNCH_ROUTER_TYPE_PSRAM) {
    	ui_draw_titlebar(NULL);

     	state.type = UI_MUSPLAY_TYPE_VGM;
      	result = ui_musplay_vgm_load(NULL, ctx->psram.size, &state.vgm);
    } else {
    	ui_draw_titlebar_filename(ctx->file.path);

	    result = f_open(&fp, ctx->file.path, FA_OPEN_EXISTING | FA_READ);
	    if (result != FR_OK) {
	        return result;
	    }
	    result = ui_musplay_identify(&fp, &state);
	    if (result != FR_OK) {
	    	goto ui_musplay_close;
	    }
		result = state.type == UI_MUSPLAY_TYPE_VGM ? ui_musplay_vgm_load(&fp, f_size(&fp), &state.vgm) : ui_musplay_wav_load(&fp, &state.wav);
    }
    if (result != FR_OK) {
    	goto ui_musplay_close;
    }

    input_wait_clear();

    ui_musplay_ui_draw1(&fp, &state);

    result = state.type == UI_MUSPLAY_TYPE_VGM ? ui_musplay_vgm_start(&fp, &state.vgm) : ui_musplay_wav_start(&fp, &state.wav);
    if (result != FR_OK) {
     	goto ui_musplay_end;
    }

    uint32_t seconds_last = 0;
    uint32_t seconds_total;
    if (state.type == UI_MUSPLAY_TYPE_VGM) {
		seconds_total = ui_musplay_vgm_get_total_seconds(&fp, &state.vgm);
	} else {
		seconds_total = state.wav.seconds_in_song;
	}
	if (seconds_total > MAX_SECONDS_TOTAL) {
		seconds_total = MAX_SECONDS_TOTAL;
	}

	ui_musplay_ui_draw2(&state, seconds_last, seconds_total, seconds_buffer);

    bool redraw_seek_position = false;

    while (true) {
    	bool queue_next_song = false;
    	uint16_t vbl_ticks_last = vbl_ticks;

    	uint8_t opt_loop = (settings.musplay >> SETTING_MUSIC_LOOP_SHIFT) & SETTING_MUSIC_LOOP_MASK;
		uint8_t opt_order = (settings.musplay >> SETTING_MUSIC_ORDER_SHIFT) & SETTING_MUSIC_ORDER_MASK;

     	result = state.type == UI_MUSPLAY_TYPE_VGM ? ui_musplay_vgm_update(&fp, &state.vgm, opt_loop == SETTING_MUSIC_LOOP_TRACK) : ui_musplay_wav_update(&fp, &state.wav);
      	if (result == UI_MUSPLAY_RESULT_END_OF_SONG) {
       		queue_next_song = true;
        } else if (result != FR_OK) {
       		break;
        }

        if (!ui_is_hidden()) {
            bool update_seconds = redraw_seek_position;
            uint32_t seconds_current = state.type == UI_MUSPLAY_TYPE_VGM ? ui_musplay_vgm_get_seconds(&fp, &state.vgm) : ui_musplay_wav_get_seconds(&fp, &state.wav);
            update_seconds |= seconds_current != seconds_last;

            if (update_seconds) {
                seconds_last = seconds_current;
                wait_for_vblank();

                bitmap_rect_fill(&ui_bitmap,
                    UI_MUS_DURATION_TEXT0_X, UI_MUS_DURATION_TEXT_Y,
                    UI_MUS_DURATION_TEXT1_X - UI_MUS_DURATION_TEXT0_X, 8,
                    BITMAP_COLOR_2BPP(MAINPAL_COLOR_BG_TRANSPARENT));

                uint16_t seconds_to_draw = seconds_current >= MAX_SECONDS_TOTAL ? MAX_SECONDS_TOTAL : seconds_current;
                seconds_to_buffer(seconds_to_draw, seconds_buffer);
                bitmapfont_draw_string(&ui_bitmap,
                    UI_MUS_DURATION_TEXT0_X, UI_MUS_DURATION_TEXT_Y,
                    seconds_buffer, 65535);

				if (seconds_current > seconds_total) {
					queue_next_song = true;
					seconds_current = seconds_total;
				}
                uint16_t bar_width = (((uint32_t) seconds_current) * (UI_MUS_DURATION_BAR_WIDTH - 2)) / seconds_total;
                if (redraw_seek_position) {
                    bitmap_rect_fill(&ui_bitmap,
                        UI_MUS_DURATION_BAR_X + 1, UI_MUS_DURATION_BAR_Y + 1,
                        UI_MUS_DURATION_BAR_WIDTH - 2, UI_MUS_DURATION_BAR_HEIGHT - 2,
                        BITMAP_COLOR_4BPP(MAINPAL_COLOR_BG_OPAQUE));
                    redraw_seek_position = false;
                }
                if (bar_width) {
                    bitmap_rect_fill(&ui_bitmap,
                        UI_MUS_DURATION_BAR_X + 1, UI_MUS_DURATION_BAR_Y + 1,
                        bar_width, UI_MUS_DURATION_BAR_HEIGHT - 2,
                        !ws_system_is_color_active() ? BITMAP_COLOR_2BPP(MAINPAL_MONO_LIGHT_GREY) : BITMAP_COLOR_4BPP(MAINPAL_COLOR_RED));
                }
            }
        }

        if (queue_next_song) {
			if (ctx->type == LAUNCH_ROUTER_TYPE_FILELIST) {
				if (opt_loop != SETTING_MUSIC_LOOP_TRACK) {
					if (opt_order == SETTING_MUSIC_ORDER_SHUFFLE) {
						ctx->filelist.list_index = filelist_find_random_index(ui_musplay_matches, ctx->filelist.list_index);
						reload_song = true;
						break;
					} else if (opt_order == SETTING_MUSIC_ORDER_PLAYLIST) {
						uint16_t prev_index = ctx->filelist.list_index;
						ctx->filelist.list_index = filelist_find_next_index(ui_musplay_matches, ctx->filelist.list_index);
						if (opt_loop == SETTING_MUSIC_LOOP_PLAYLIST || prev_index < ctx->filelist.list_index) {
							reload_song = true;
						}
						break;
					}
				} else if (state.type == UI_MUSPLAY_TYPE_WAV) {
					f_lseek(&fp, state.wav.data_start);
					redraw_seek_position = true;
				}
			} else {
				if (opt_loop == SETTING_MUSIC_LOOP_NONE) {
					break;
				}
			}
        }

        while (vbl_ticks == vbl_ticks_last) {
            ia16_halt();
        }

        input_update();
        if (input_pressed) {
	        if (input_pressed & WS_KEY_B) {
	            break;
	        }

	        if (input_pressed & WS_KEY_START) {
				open_settings = true;
				reload_song = true;
				break;
	        }

	        // Seek left/right
	        if (state.type == UI_MUSPLAY_TYPE_WAV) {
		        int32_t new_pos = INT_MIN;
		        uint32_t seek_distance = state.wav.bytes_per_second * 3;
		        if (input_pressed & WS_KEY_X4) {
		            new_pos = f_tell(&fp) - seek_distance;
		        } else if (input_pressed & WS_KEY_X2) {
		            new_pos = f_tell(&fp) + seek_distance;
		        }
		        if (new_pos != INT_MIN && new_pos < (state.wav.data_start + state.wav.data_length - WAV_BUFFER_SIZE)) {
		            if (new_pos < state.wav.data_start) new_pos = state.wav.data_start;
		            f_lseek(&fp, new_pos);
		            redraw_seek_position = true;
		        }
	        }

	        // Switch song left/right
	        if (ctx->type == LAUNCH_ROUTER_TYPE_FILELIST) {
				uint16_t new_index = ctx->filelist.list_index;
				ws_bank_with_flash(WS_CART_BANK_FLASH_DISABLE, {
			        if (input_pressed & WS_KEY_Y4) {
						new_index = filelist_find_prev_index(ui_musplay_matches, new_index);
			        } else if (input_pressed & WS_KEY_Y2) {
						new_index = filelist_find_next_index(ui_musplay_matches, new_index);
					}
				});
				if (new_index != ctx->filelist.list_index) {
					ctx->filelist.list_index = new_index;
					reload_song = true;
					break;
				}
	        }
        }
    }

ui_musplay_end:
	if (state.type == UI_MUSPLAY_TYPE_VGM) {
		ui_musplay_vgm_deinit(&state.vgm);
	} else {
		ui_musplay_wav_deinit(&state.wav);
	}

ui_musplay_close:
	if (ctx->type != LAUNCH_ROUTER_TYPE_PSRAM) {
		result = f_close_result(&fp, result);
	}

    if (ui_is_hidden()) {
        ui_init();
        ui_layout_bars_init();
    }

    if (open_settings) {
		ui_settings(&settings_music);
    }

    if (reload_song) {
    	launch_router_sync_filelist_index(ctx);
		goto reopen_file;
	}

   	ui_show();

    return result;
}
