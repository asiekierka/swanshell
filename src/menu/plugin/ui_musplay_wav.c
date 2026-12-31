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

// WAV_BUFFER0, WAV_BUFFER1
#include "util/wav.h"
#include <nilefs/ff.h>
#pragma GCC diagnostic ignored "-Wshift-count-overflow"

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <ws.h>
#include <nilefs.h>
#include "errors.h"
#include "../ui/ui.h"
#include "ui_musplay.h"

#define WAV_BUFFER_LINEAR0 (!ws_system_is_color_active() ? 0x2000L : 0xC000L)
#define WAV_BUFFER_LINEAR1 (WAV_BUFFER_LINEAR0 + WAV_BUFFER_SIZE)
#define WAV_BUFFER0 MK_FP(WAV_BUFFER_LINEAR0 >> 16, WAV_BUFFER_LINEAR0 & 0xFFFF)
#define WAV_BUFFER1 MK_FP(WAV_BUFFER_LINEAR1 >> 16, WAV_BUFFER_LINEAR1 & 0xFFFF)

#define POSITION_COUNTER_INCR *((volatile uint32_t*) 0x18)
#define POSITION_COUNTER *((volatile uint32_t*) 0x1C)
#define POSITION_COUNTER_HIGH *((volatile uint16_t*) 0x1E)
#define POSITION_COUNTER_MASK_XOR *((volatile uint8_t*) 0x14)
#define POSITION_COUNTER_START *((volatile uint8_t*) 0x15)
#define POSITION_COUNTER_MASK_AND *((volatile uint8_t*) 0x16)
#define POSITION_COUNTER_MASK_OR *((volatile uint8_t*) 0x17)

__attribute__((interrupt))
void ui_wavplay_irq_8_mono(void);
__attribute__((interrupt))
void ui_wavplay_irq_8_mono_24khz(void);

int ui_musplay_wav_load(FIL *fp, wavplay_state_t *state) {
	int16_t result;
	unsigned int br;

	memset(WAV_BUFFER0, 0, WAV_BUFFER_SIZE * 2);
    state->fmt.channels = 0;
    state->info_chunk_size = 0;

    riff_list_header_t chunk_info;
    if ((result = f_read(fp, &chunk_info, 12, &br)) != FR_OK) {
        return result;
    }
    if (chunk_info.chunk.id != RIFF_CHUNK_RIFF || chunk_info.format != RIFF_CHUNK_WAVE) {
        return ERR_FILE_FORMAT_INVALID;
    }

    while (true) {
        if ((result = f_read(fp, &chunk_info, 8, &br)) != FR_OK) {
            return result;
        }

        uint32_t next_chunk_offset = f_tell(fp) + chunk_info.chunk.size;

        if (chunk_info.chunk.id == RIFF_CHUNK_data) {
            if (state->fmt.channels == 0) {
                // fmt chunk not found
                return ERR_FILE_FORMAT_INVALID;
            }
            state->data_start = f_tell(fp);
            state->data_length = chunk_info.chunk.size;
            break;
        } else if (chunk_info.chunk.id == RIFF_CHUNK_fmt) {
            if ((result = f_read(fp, &state->fmt, sizeof(riff_chunk_fmt_t), &br)) != FR_OK) {
                return result;
            }
        } else if (chunk_info.chunk.id == RIFF_CHUNK_LIST) {
	        if ((result = f_read(fp, &chunk_info.format, 4, &br)) != FR_OK) {
	            return result;
	        }
			if (chunk_info.format == RIFF_CHUNK_INFO) {
				state->info_chunk_offset = f_tell(fp);
				state->info_chunk_size = chunk_info.chunk.size - 4;
			}
        }

        if ((result = f_lseek(fp, next_chunk_offset)) != FR_OK) {
            return result;
        }
    }

    if (state->fmt.format != WAV_FORMAT_PCM) {
        return ERR_FILE_FORMAT_INVALID;
    }

    if (state->fmt.sample_rate >= 65536 || state->fmt.sample_rate < 1) {
        return ERR_FILE_FORMAT_INVALID;
    }

    state->bytes_per_sample = (state->fmt.channels * (state->fmt.bits_per_sample >> 3));
    state->bytes_per_second = (uint32_t) state->bytes_per_sample * state->fmt.sample_rate;
    state->seconds_in_song = state->data_length / state->bytes_per_second;

    return FR_OK;
}

int16_t ui_musplay_wav_start(FIL *fp, wavplay_state_t *state) {
	int16_t result;
	unsigned int br;

	// On mono models, the WAV buffer lives in tile RAM. Disable the screen.
    if (!ws_system_is_color_active()) {
        ui_hide();
    }

    // Preload playback buffer contents.
    f_lseek(fp, state->data_start);
    if ((result = f_read(fp, WAV_BUFFER0, WAV_BUFFER_SIZE * 2, &br)) != FR_OK) {
    	return result;
    }
    state->next_buffer = 0;

    outportb(WS_SOUND_CH_CTRL_PORT, 0);
    outportb(WS_SOUND_OUT_CTRL_PORT, 0);

    bool use_irq = true;
    if (ws_system_is_color_active()) {
        if (state->fmt.channels == 1 && state->fmt.bits_per_sample == 8)
            if (state->fmt.sample_rate == 24000 || state->fmt.sample_rate == 12000 || state->fmt.sample_rate == 6000 || state->fmt.sample_rate == 4000)
                use_irq = false;
    }
    state->use_irq = use_irq;

    if (use_irq) {
        if ((state->fmt.channels != 1 && state->fmt.channels != 2) || (state->fmt.bits_per_sample != 8 && state->fmt.bits_per_sample != 16)) {
        	return ERR_FILE_FORMAT_INVALID;
        }

        POSITION_COUNTER_MASK_AND = 0xFF ^ (state->bytes_per_sample - 1);
        POSITION_COUNTER_MASK_OR = (state->fmt.bits_per_sample >> 3) - 1;
        POSITION_COUNTER_MASK_XOR = state->fmt.bits_per_sample == 16 ? 0x80 : 0x00;

        uint16_t irq_handler_freq = state->fmt.sample_rate > 12000 ? 24000 : 12000;
        uint16_t timer_step = 0;
        timer_step = state->fmt.sample_rate > irq_handler_freq ? 1 : irq_handler_freq / state->fmt.sample_rate;
        uint16_t timer_sample_rate = irq_handler_freq / timer_step;

        POSITION_COUNTER = 0;
        POSITION_COUNTER_INCR = ((((uint32_t) state->fmt.sample_rate << 16) / timer_sample_rate) << (15 - WAV_BUFFER_SHIFT)) * state->bytes_per_sample;
        POSITION_COUNTER_START = WAV_BUFFER_LINEAR0 >> 8;

        outportb(WS_SOUND_VOICE_SAMPLE_PORT, 0x80);
        outportb(WS_SOUND_CH_CTRL_PORT, WS_SOUND_CH_CTRL_CH2_ENABLE | WS_SOUND_CH_CTRL_CH2_VOICE);
        outportb(WS_SOUND_VOICE_VOL_PORT, WS_SOUND_VOICE_VOL_LEFT_FULL | WS_SOUND_VOICE_VOL_RIGHT_FULL);
        outportb(WS_SOUND_OUT_CTRL_PORT, WS_SOUND_OUT_CTRL_HEADPHONE_ENABLE | WS_SOUND_OUT_CTRL_SPEAKER_ENABLE | WS_SOUND_OUT_CTRL_SPEAKER_VOLUME_400);

        ia16_disable_irq();
        ws_int_set_handler(WS_INT_HBL_TIMER, irq_handler_freq == 24000 ? ui_wavplay_irq_8_mono_24khz : ui_wavplay_irq_8_mono);
        outportw(WS_TIMER_HBL_RELOAD_PORT, timer_step);
        outportw(WS_TIMER_CTRL_PORT, WS_TIMER_CTRL_HBL_REPEAT);
        ws_int_enable(WS_INT_ENABLE_HBL_TIMER);
        ia16_enable_irq();
    } else {
        outportb(WS_SOUND_VOICE_SAMPLE_PORT, 0x80);
        outportb(WS_SOUND_CH_CTRL_PORT, WS_SOUND_CH_CTRL_CH2_ENABLE | WS_SOUND_CH_CTRL_CH2_VOICE);
        outportb(WS_SOUND_VOICE_VOL_PORT, WS_SOUND_VOICE_VOL_LEFT_FULL | WS_SOUND_VOICE_VOL_RIGHT_FULL);
        outportb(WS_SOUND_OUT_CTRL_PORT, WS_SOUND_OUT_CTRL_HEADPHONE_ENABLE | WS_SOUND_OUT_CTRL_SPEAKER_ENABLE | WS_SOUND_OUT_CTRL_SPEAKER_VOLUME_400);

        outportw(WS_SDMA_SOURCE_L_PORT, WAV_BUFFER_LINEAR0);
        outportb(WS_SDMA_SOURCE_H_PORT, 0);
        outportw(WS_SDMA_LENGTH_L_PORT, WAV_BUFFER_SIZE * 2);
        outportb(WS_SDMA_LENGTH_H_PORT, 0);

        uint8_t rate;
        if (state->fmt.sample_rate == 24000)
            rate = 3;
        else if (state->fmt.sample_rate == 12000)
            rate = 2;
        else if (state->fmt.sample_rate == 6000)
            rate = 1;
        else
            rate = 0;

        outportb(WS_SDMA_CTRL_PORT, WS_SDMA_CTRL_ENABLE | rate | WS_SDMA_CTRL_REPEAT | WS_SDMA_CTRL_TARGET_CH2);
    }

    return FR_OK;
}

int16_t ui_musplay_wav_update(FIL *fp, wavplay_state_t *state) {
	int16_t result;

	unsigned int bytes_read = 0;
    bool read_next = false;

    if (state->next_buffer == 1) {
        if (state->use_irq) {
            read_next = !(POSITION_COUNTER_HIGH & 0x8000);
        } else {
            read_next = inportw(WS_SDMA_SOURCE_L_PORT) < WAV_BUFFER_LINEAR1;
        }
        if (read_next) {
            if ((result = f_read(fp, WAV_BUFFER1, WAV_BUFFER_SIZE, &bytes_read)) != FR_OK || bytes_read < WAV_BUFFER_SIZE) {
            	return result == FR_OK ? UI_MUSPLAY_RESULT_END_OF_SONG : result;
            }
            state->next_buffer = 0;
        }
    } else {
        if (state->use_irq) {
            read_next = (POSITION_COUNTER_HIGH & 0x8000);
        } else {
            read_next = inportw(WS_SDMA_SOURCE_L_PORT) >= WAV_BUFFER_LINEAR1;
        }
        if (read_next) {
            if ((result = f_read(fp, WAV_BUFFER0, WAV_BUFFER_SIZE, &bytes_read)) != FR_OK || bytes_read < WAV_BUFFER_SIZE) {
                return result == FR_OK ? UI_MUSPLAY_RESULT_END_OF_SONG : result;
            }
            state->next_buffer = 1;
        }
    }

    return FR_OK;
}

void ui_musplay_wav_deinit(wavplay_state_t *state) {
	if (state->use_irq) {
        ws_int_disable(WS_INT_ENABLE_HBL_TIMER);
        outportw(WS_TIMER_CTRL_PORT, 0);
    } else {
        outportb(WS_SDMA_CTRL_PORT, 0);
    }
    outportb(WS_SOUND_OUT_CTRL_PORT, 0);
    outportb(WS_SOUND_CH_CTRL_PORT, 0);
}

uint32_t ui_musplay_wav_get_seconds(FIL *fp, wavplay_state_t *state) {
	return (uint32_t) (f_tell(fp) - state->data_start) / state->bytes_per_second;
}
