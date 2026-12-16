/**
 * Copyright (c) 2024, 2025 Adrian Siekierka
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

#ifndef LAUNCH_ATHENA_H_
#define LAUNCH_ATHENA_H_

#include "launch.h"

// "#!ws" in little-endian
#define WW_FX_MAGIC 0x73772123

/**
 * @brief Start loading AthenaOS environment.
 *
 * @param bios_path Path to .bin file containing AthenaBIOS.
 * @param os_path Path to .bin file containing AthenaOS.
 * @return int16_t Error code, if any.
 */
int16_t launch_athena_begin(const char __far *bios_path, const char __far *os_path);

/**
 * @brief Launch AthenaOS environment.
 *
 * @return int16_t Error code, if any.
 */
int16_t launch_athena_jump(void);

/**
 * @brief Start creating a ROM file layout.
 *
 * @return int16_t Error code, if any.
 */
int16_t launch_athena_romfile_begin(void);

typedef enum {
    ATHENA_ROMFILE_TYPE_ROM0,
    ATHENA_ROMFILE_TYPE_ROM0_BOOT,
    ATHENA_ROMFILE_TYPE_RAM0
} athena_romfile_type_t;

/**
 * @brief Add file to ROM layout.
 *
 * @param path File path.
 * @param type File target (rom0, rom0 bootable, ram0).
 * @param id Pointer to write generated 32-bit save discriminator ID to.
 * @param mtime Freya filesystem timestamp for file.
 * @return int16_t Error code, if any.
 */
int16_t launch_athena_romfile_add(const char *path, athena_romfile_type_t type, uint32_t *id, uint32_t mtime);

/**
 * @brief Boot the file pointed to by path, with its directory contents as rom0
 * and a surrouding save directory as ram0.
 */
int16_t launch_athena_boot(char *path, uint16_t flags);

/**
 * @brief Copy SRAM contents to directory
 *
 * @param pathbuf Directory path, as writable buffer with at least 17 extra bytes free.
 * @return int16_t Error code, if any.
 */
int16_t launch_athena_restore_ram0(char *pathbuf);

#endif /* LAUNCH_ATHENA_H_ */
