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

#ifndef FILELIST_H_
#define FILELIST_H_

#include <ws.h>
#include <nilefs.h>
#include "util/file.h"

#define FILELIST_ENTRY_SHIFT 8
#define FILELIST_MAX_FILES 1524
#define FILELIST_RAM_BANK_OFFSET 1
#define FILELIST_INDEX_BANK 6
#define FILELIST_INDEXES ((uint16_t __far*) MK_FP(WS_SRAM_SEGMENT, 0xF410))
#define FILELIST_COUNT (*((uint16_t __far*) MK_FP(WS_SRAM_SEGMENT, 0xFFFE)))

typedef struct {
    FILINFO fno;
    uint8_t extension_loc;
} filelist_entry_t;

_Static_assert(sizeof(filelist_entry_t) <= (1 << FILELIST_ENTRY_SHIFT), "Invalid filelist entry size");

#define FILELIST_ENTRY_HAS_EXTENSION(entry) ((entry)->extension_loc != 255)
#define FILELIST_ENTRY_GET_EXTENSION(entry) ((entry)->fno.fname + (entry)->extension_loc)

__attribute__((always_inline))
static inline bool filelist_is_unsorted_indexes_same_bank(uint16_t a, uint16_t b) {
    return (a >> FILELIST_ENTRY_SHIFT) == (b >> FILELIST_ENTRY_SHIFT);
}

__attribute__((always_inline))
static inline filelist_entry_t __far *filelist_open_index_unsorted(uint16_t offset) {
    outportw(WS_CART_EXTBANK_RAM_PORT, FILELIST_RAM_BANK_OFFSET + (offset >> FILELIST_ENTRY_SHIFT));
    return MK_FP(WS_SRAM_SEGMENT, offset << FILELIST_ENTRY_SHIFT);
}

__attribute__((always_inline))
static inline filelist_entry_t __far *filelist_get_index_unsorted_pointer(uint16_t offset) {
    return MK_FP(WS_SRAM_SEGMENT, offset << FILELIST_ENTRY_SHIFT);
}

__attribute__((always_inline))
static inline filelist_entry_t __far *filelist_open_index(uint16_t offset) {
    outportw(WS_CART_EXTBANK_RAM_PORT, FILELIST_INDEX_BANK);
    return filelist_open_index_unsorted(FILELIST_INDEXES[offset]);
}

/**
 * Open a directory in the file list.
 * @param path The directory path.
 * @param predicate Optional predicate used to filter files which end up on the list.
 * @return Error code, or 0 if successful.
 */
int16_t filelist_open_directory(const char *path, filinfo_predicate_t predicate);

static inline bool filelist_is_open(void) {
	return FILELIST_COUNT > 0;
}

void filelist_close(void);

// filelist_qsort.c
void filelist_qsort(int (*compar)(const filelist_entry_t __far*, const filelist_entry_t __far*, void*), void *userdata);

#endif /* FILELIST_H_ */
