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

#include "filelist.h"
#include <stdlib.h>

int16_t filelist_open_directory(const char *path, filinfo_predicate_t predicate) {
    DIR dir;
    uint16_t file_count = 0;
    FILELIST_COUNT = 0;

    uint8_t result = f_opendir(&dir, path);
	if (result != FR_OK)
		return result;
	while (true) {
        filelist_entry_t __far* fno = filelist_open_index_unsorted(file_count);
		result = f_readdir(&dir, &fno->fno);

        // Invalid/empty result?
		if (result != FR_OK) {
            f_closedir(&dir);
            return result;
        }
		if (fno->fno.fname[0] == 0)
			break;

  		const char __far* ext_loc = (fno->fno.fattrib & AM_DIR) ? NULL : strrchr(fno->fno.fname, '.');
  		if (!predicate(&fno->fno, ext_loc))
            continue;

        // Cache extension location
        fno->extension_loc = ext_loc == NULL ? 255 : ext_loc - fno->fno.fname;

        file_count++;
        if (file_count >= FILELIST_MAX_FILES)
            break;
	}
	f_closedir(&dir);

    outportw(WS_CART_EXTBANK_RAM_PORT, FILELIST_INDEX_BANK);
    for (int i = 0; i < file_count; i++)
        FILELIST_INDEXES[i] = i;
    FILELIST_COUNT = file_count;
    return FR_OK;
}

void filelist_close(void) {
	FILELIST_COUNT = 0;
}

uint16_t filelist_count_files(filinfo_predicate_t predicate) {
	ws_bank_t prev_ram_bank = ws_bank_ram_get();
	outportw(WS_CART_EXTBANK_RAM_PORT, FILELIST_INDEX_BANK);

	uint16_t file_count = FILELIST_COUNT;
	uint16_t files_found = 0;

	for (uint16_t i = 0; i < file_count; i++) {
		filelist_entry_t __far* fno = filelist_open_index_unsorted(i);
  		if (predicate(&fno->fno, FILELIST_ENTRY_GET_EXTENSION_OR_NULL(fno)))
    		files_found++;
	}

	ws_bank_ram_set(prev_ram_bank);

	return files_found;
}

uint16_t filelist_find_random_index(filinfo_predicate_t predicate, uint16_t index) {
	uint16_t filtered_count = filelist_count_files(predicate);
	if (filtered_count <= 1) {
		return index;
	}
	uint16_t entries_to_skip = rand() % filtered_count;

	ws_bank_t prev_ram_bank = ws_bank_ram_get();
	outportw(WS_CART_EXTBANK_RAM_PORT, FILELIST_INDEX_BANK);

	uint16_t file_count = FILELIST_COUNT;

	for (uint16_t i = 0; i < file_count; i++) {
		filelist_entry_t __far* fno = filelist_open_index(i);
		if (predicate(&fno->fno, FILELIST_ENTRY_GET_EXTENSION_OR_NULL(fno))) {
			index = i;
			if (entries_to_skip == 0) {
				break;
			}
			entries_to_skip--;
		}
	}

	ws_bank_ram_set(prev_ram_bank);
	return index;
}

uint16_t filelist_find_adjacent_index(filinfo_predicate_t predicate, uint16_t index, int delta) {
	ws_bank_t prev_ram_bank = ws_bank_ram_get();
	outportw(WS_CART_EXTBANK_RAM_PORT, FILELIST_INDEX_BANK);

	uint16_t file_count = FILELIST_COUNT;

	for (uint16_t i = 0; i < file_count; i++) {
		// Advance index
		if (delta > 0) {
			if (index >= file_count - delta) {
				index = 0;
			} else {
				index += delta;
			}
		} else {
			if (index < -delta) {
				index = file_count - 1;
			} else {
				index += delta;
			}
		}

		filelist_entry_t __far* fno = filelist_open_index(index);
		if (predicate(&fno->fno, FILELIST_ENTRY_GET_EXTENSION_OR_NULL(fno)))
    		break;
	}

	ws_bank_ram_set(prev_ram_bank);

	return index;
}
