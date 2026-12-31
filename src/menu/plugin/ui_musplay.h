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

#ifndef UI_MUSPLAY_H_
#define UI_MUSPLAY_H_

#include <wonderful.h>
#include <nilefs.h>
#include "launch/launch_router.h"
#include "vgm/vgm.h"
#include "util/wav.h"

#define WAV_BUFFER_SHIFT 12
#define WAV_BUFFER_SIZE (1 << (WAV_BUFFER_SHIFT))

#define UI_MUSPLAY_RESULT_END_OF_SONG 0x7FFF

typedef struct {
	uint32_t data_start;
	uint32_t data_length;
	riff_chunk_fmt_t fmt;
	bool use_irq;
	uint8_t next_buffer;
	uint8_t bytes_per_sample;
	uint32_t bytes_per_second;
    uint32_t seconds_in_song;

    uint32_t info_chunk_offset;
    int32_t info_chunk_size;
} wavplay_state_t;

typedef struct {
	uint16_t bank;
	uint8_t vtotal_initial;
	vgm_state_t state;
} vgmplay_state_t;

#define UI_MUSPLAY_TYPE_WAV 0
#define UI_MUSPLAY_TYPE_VGM 1

typedef struct {
	uint8_t type;
	union {
		vgmplay_state_t vgm;
		wavplay_state_t wav;
	};
} musplay_state_t;

int ui_musplay(launch_router_context_t *ctx);
bool ui_musplay_matches(const FILINFO __far *f, const char __far *ext);

// ui_musplay_vgm.c

int ui_musplay_vgm_load(FIL *fp, uint32_t size, vgmplay_state_t *state);
int16_t ui_musplay_vgm_start(FIL *fp, vgmplay_state_t *state);
int16_t ui_musplay_vgm_update(FIL *fp, vgmplay_state_t *state, bool loop);
void ui_musplay_vgm_deinit(vgmplay_state_t *state);
uint32_t ui_musplay_vgm_get_seconds(FIL *fp, vgmplay_state_t *state);

// ui_musplay_wav.c

int ui_musplay_wav_load(FIL *fp, wavplay_state_t *state);
int16_t ui_musplay_wav_start(FIL *fp, wavplay_state_t *state);
int16_t ui_musplay_wav_update(FIL *fp, wavplay_state_t *state);
void ui_musplay_wav_deinit(wavplay_state_t *state);
uint32_t ui_musplay_wav_get_seconds(FIL *fp, wavplay_state_t *state);
uint32_t ui_musplay_vgm_get_total_seconds(FIL *fp, vgmplay_state_t *state);

#endif /* UI_MUSPLAY_H_ */
