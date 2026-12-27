/**
 * Copyright (c) 2025, 2026 Adrian Siekierka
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

#include <ws.h>
#include "iconv.h"

int32_t iconv_sjis_to_utf8_next(const char __far** s, uint16_t tbl_bank) {
    uint8_t ch = *((*s)++);
    if ((ch >= 0x81 && ch <= 0x9F) || (ch >= 0xE0 && ch <= 0xEF)) {
        uint8_t chl = *((*s)++);
        if (chl < 0x40 || chl >= 0xFD) {
            return '?';
        }
        uint16_t ch_index = (chl - 0x40);
        if (ch >= 0xE0) {
            ch_index += (ch - 0xE0 + 0x1F) * (0xFD - 0x40);
        } else {
            ch_index += (ch - 0x81) * (0xFD - 0x40);
        }
        ws_bank_rom1_set(tbl_bank);
        const uint16_t __far *tbl = MK_FP(0x3000, 0);
        uint16_t result = tbl[ch_index];
        return result;
    } else if (ch >= 0xA0 && ch < 0xE0) {
        return 0xFF60 + (ch - 0xA0);
    } else if (ch <= 0x7E) {
        return ch;
    } else {
        return -1;
    }
}
