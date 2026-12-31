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

#ifndef LAUNCH_ROUTER_H_
#define LAUNCH_ROUTER_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <wonderful.h>

// Flags
#define LAUNCH_ROUTER_USE_SERIAL_OUT 0x01

// Output codes
#define LAUNCH_ROUTER_OK_SRAM_UNCHANGED 0x7FFF

#define LAUNCH_ROUTER_TYPE_PSRAM 0
#define LAUNCH_ROUTER_TYPE_FILE 1
#define LAUNCH_ROUTER_TYPE_FILELIST 2

typedef struct {
	uint8_t type;
	uint8_t flags; // LAUNCH_ROUTER_USE_SERIAL_OUT
	struct {
		char *path; ///< File path.
		const char *ext; ///< File extension.
	} file;
	union {
		struct {
			uint16_t list_index; ///< Index in file list, if type == FILELIST
		} filelist;
		struct {
			uint32_t size; ///< Size of data in PSRAM, in bytes.
		} psram;
	};
} launch_router_context_t;

/**
 * Route a file open request to the correct tool.
 *
 * This function may modify SRAM contents - make sure to re-initialize them after running
 * based on the return value.
 *
 * @param ctx Request context.
 * @return Error code, or 0 on success with potential SRAM tampering, or LAUNCH_ROUTER_OK_SRAM_UNCHANGED on success without SRAM tampering.
 */
int16_t launch_router(launch_router_context_t *ctx);

int16_t launch_router_psram(launch_router_context_t *ctx);
int16_t launch_router_file(launch_router_context_t *ctx);

/**
 * Write the file name pointed to by the filelist index to the path buffer.
 */
void launch_router_sync_filelist_index(launch_router_context_t *ctx);

#endif /* LAUNCH_ROUTER_H_ */
