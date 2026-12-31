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

#ifndef UTIL_WAV_H_
#define UTIL_WAV_H_

#include <stdbool.h>
#include <stdint.h>
#include <wonderful.h>

#define RIFF_CHUNK_RIFF 0x46464952
#define RIFF_CHUNK_WAVE 0x45564157
#define RIFF_CHUNK_fmt  0x20746D66
#define RIFF_CHUNK_data 0x61746164
#define RIFF_CHUNK_LIST 0x5453494C
#define RIFF_CHUNK_INFO 0x4F464E49
#define RIFF_CHUNK_IART 0x54524149
#define RIFF_CHUNK_INAM 0x4D414E49
#define RIFF_CHUNK_IPRD 0x44525049
#define RIFF_CHUNK_IPRT 0x54525049

#define WAV_FORMAT_PCM 1

typedef struct {
	uint32_t id;
	uint32_t size;
} riff_chunk_header_t;

typedef struct {
	riff_chunk_header_t chunk;
	uint32_t format;
} riff_list_header_t;

typedef struct {
    uint16_t format;
    uint16_t channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
} riff_chunk_fmt_t;

#endif /* UTIL_WAV_H_ */
