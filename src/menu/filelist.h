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

#include <stdint.h>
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

/**
 * Check if a file list entry has a file extension (such as .dat).
 */
#define FILELIST_ENTRY_HAS_EXTENSION(entry) ((entry)->extension_loc != 255)
/**
 * Return the pointer to a file list entry's file extension string (such as ".dat").
 * Only valid if FILELIST_ENTRY_HAS_EXTENSION(...) evaluates to true!
 */
#define FILELIST_ENTRY_GET_EXTENSION(entry) ((entry)->fno.fname + (entry)->extension_loc)
/**
 * Return the pointer to a file list entry's file extension string (such as ".dat"), or NULL.
 */
#define FILELIST_ENTRY_GET_EXTENSION_OR_NULL(entry) (FILELIST_ENTRY_HAS_EXTENSION((entry)) ? ((entry)->fno.fname + (entry)->extension_loc) : NULL)

/**
 * Check if two unsorted file list indexes are contained in the same bank.
 */
__attribute__((always_inline))
static inline bool filelist_is_unsorted_indexes_same_bank(uint16_t a, uint16_t b) {
    return (a >> FILELIST_ENTRY_SHIFT) == (b >> FILELIST_ENTRY_SHIFT);
}

/**
 * Set the SRAM bank and return the pointer for a given unsorted file list index.
 */
__attribute__((always_inline))
static inline filelist_entry_t __far *filelist_open_index_unsorted(uint16_t offset) {
    outportw(WS_CART_EXTBANK_RAM_PORT, FILELIST_RAM_BANK_OFFSET + (offset >> FILELIST_ENTRY_SHIFT));
    return MK_FP(WS_SRAM_SEGMENT, offset << FILELIST_ENTRY_SHIFT);
}

/**
 * Return the pointer for a given unsorted file list index without setting the SRAM bank.
 */
__attribute__((always_inline))
static inline filelist_entry_t __far *filelist_get_index_unsorted_pointer(uint16_t offset) {
    return MK_FP(WS_SRAM_SEGMENT, offset << FILELIST_ENTRY_SHIFT);
}

/**
 * Set the SRAM bank and return the pointer for a given sorted file list index.
 */
__attribute__((always_inline))
static inline filelist_entry_t __far *filelist_open_index(uint16_t offset) {
    outportw(WS_CART_EXTBANK_RAM_PORT, FILELIST_INDEX_BANK);
    return filelist_open_index_unsorted(FILELIST_INDEXES[offset]);
}

/**
 * Open a directory in the file list.
 * Clobbers the currently opened RAM bank.
 *
 * @param path The directory path.
 * @param predicate Optional predicate used to filter files which end up on the list.
 * @return Error code, or 0 if successful.
 */
int16_t filelist_open_directory(const char *path, filinfo_predicate_t predicate);

/**
 * Check if any files are present in the file list.
 */
static inline bool filelist_is_open(void) {
	return FILELIST_COUNT > 0;
}

/**
 * Clear the opened file list.
 */
void filelist_close(void);

/**
 * Count files matching a given predicate.
 */
uint16_t filelist_count_files(filinfo_predicate_t predicate);

/**
 * Get a random index matching a given predicate.
 *
 * @param index Starting index.
 */
uint16_t filelist_find_random_index(filinfo_predicate_t predicate, uint16_t index);

/**
 * Get the adjacent index matching a given predicate.
 *
 * @param index Starting index.
 * @param delta The value to advance the search by; -1 or 1.
 */
uint16_t filelist_find_adjacent_index(filinfo_predicate_t predicate, uint16_t index, int delta);

/**
 * Get the previous index matching a given predicate.
 *
 * @param index Starting index.
 */
static inline uint16_t filelist_find_prev_index(filinfo_predicate_t predicate, uint16_t index) {
	return filelist_find_adjacent_index(predicate, index, -1);
}

/**
 * Get the next index matching a given predicate.
 *
 * @param index Starting index.
 */
static inline uint16_t filelist_find_next_index(filinfo_predicate_t predicate, uint16_t index) {
	return filelist_find_adjacent_index(predicate, index, 1);
}

// filelist_qsort.c
/**
 * Sort the FILELIST_INDEXES array using a comparison function.
 */
void filelist_qsort(int (*compar)(const filelist_entry_t __far*, const filelist_entry_t __far*, void*), void *userdata);

#endif /* FILELIST_H_ */
