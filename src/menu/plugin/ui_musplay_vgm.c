/**
 * Copyright (c) 2024, 2025, 2026 Adrian Siekierka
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

#include "util/asset_heap.h"
#include "util/file.h"
#include "util/memops.h"
#include "util/util.h"
#include <nilefs/ff.h>
#include <ws/memory.h>
#pragma GCC diagnostic ignored "-Wshift-count-overflow"

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <ws.h>
#include <nilefs.h>
#include "errors.h"
#include "../ui/ui.h"
#include "ui_musplay.h"

static vgm_state_t *vgm_state;

void  __attribute__((interrupt, assume_ss_data)) vgm_interrupt_handler(void) {
    while (true) {
        outportw(WS_TIMER_HBL_RELOAD_PORT, 65535);
        uint16_t result = vgm_play(vgm_state);
        uint16_t ticks_elapsed = inportw(WS_TIMER_HBL_COUNTER_PORT) ^ 65535;
        if (result == VGM_PLAYBACK_FINISHED) {
            vgm_state->bank = 0xFF;
            outportb(WS_TIMER_CTRL_PORT, 0);
        } else if (result > (ticks_elapsed + 1)) {
            outportw(WS_TIMER_HBL_RELOAD_PORT, result - ticks_elapsed);
        } else {
            continue;
        }

        ws_int_ack(WS_INT_ACK_HBL_TIMER);
        return;
    }
}

int ui_musplay_vgm_load(FIL *fp, uint32_t size, vgmplay_state_t *state) {
	int16_t result;
	uint16_t vgm_banks_used = (size + 65535L) >> 16;

	state->bank = 0;
	ws_bank_with_flash(WS_CART_BANK_FLASH_ENABLE, {
		if (fp != NULL) {
		    if (vgm_banks_used > asset_heap_get_free_first_banks()) {
		        return ERR_FILE_TOO_LARGE;
		    }

		   	result = f_read_rom_banked(fp, 0, size, NULL, NULL);
		   	if (result != FR_OK) {
		  		return result;
		   	}
		}
	    result = memops_unpack_psram_data_if_gzip(&state->bank, vgm_banks_used, size);
	    if (result == ERR_MCU_BIN_CORRUPT) {
	    	// not a gzip file
	    	state->bank = 0;
	     	return FR_OK;
	    } else {
	    	return result;
	    }
	});
}

int16_t ui_musplay_vgm_start(FIL *fp, vgmplay_state_t *state) {
	vgm_state = &state->state;
	state->vtotal_initial = inportb(WS_LCD_VTOTAL_PORT);

    ws_sound_reset();
    outportb(WS_SOUND_WAVE_BASE_PORT, WS_SOUND_WAVE_BASE_ADDR(0x3FC0));

    if (!vgm_init(vgm_state, state->bank, 0)) {
        ws_sound_reset();
        return ERR_FILE_FORMAT_INVALID;
    }

    if (vgm_state->flags & VGM_FLAG_USES_IRAM) {
    	ui_unload_wallpaper();
    }

   	state->state.loops = state->state.loop_frames ? 2 : 1;

    outportb(WS_SOUND_OUT_CTRL_PORT, WS_SOUND_OUT_CTRL_SPEAKER_ENABLE | WS_SOUND_OUT_CTRL_HEADPHONE_ENABLE | WS_SOUND_OUT_CTRL_SPEAKER_VOLUME_100);

    outportw(WS_TIMER_HBL_RELOAD_PORT, 2);
    outportb(WS_TIMER_CTRL_PORT, WS_TIMER_CTRL_HBL_REPEAT);

    ws_int_set_handler(WS_INT_HBL_TIMER, (ia16_int_handler_t) vgm_interrupt_handler);
    ws_int_enable(WS_INT_ENABLE_HBL_TIMER);

    return FR_OK;
}

int16_t ui_musplay_vgm_update(FIL *fp, vgmplay_state_t *state, bool loop) {
	if (vgm_state->bank == 0xFF) {
		return UI_MUSPLAY_RESULT_END_OF_SONG;
	}
	if (!loop && vgm_state->loops <= 0) {
		return UI_MUSPLAY_RESULT_END_OF_SONG;
	}
	return FR_OK;
}

void ui_musplay_vgm_deinit(vgmplay_state_t *state) {
	ws_int_disable(WS_INT_ENABLE_HBL_TIMER | WS_INT_ENABLE_LINE_MATCH);
    outportb(WS_TIMER_CTRL_PORT, 0);
    ws_sound_reset();

    if (inportb(WS_LCD_VTOTAL_PORT) != state->vtotal_initial) {
        lcd_set_vtotal(state->vtotal_initial);
    }

    outportb(WS_CART_BANK_FLASH_PORT, WS_CART_BANK_FLASH_DISABLE);
}

uint32_t ui_musplay_vgm_get_seconds(FIL *fp, vgmplay_state_t *state) {
	return state->state.played_frames / 44100;
}

uint32_t ui_musplay_vgm_get_total_seconds(FIL *fp, vgmplay_state_t *state) {
	return (state->state.total_frames + state->state.loop_frames + 44099) / 44100;
}
