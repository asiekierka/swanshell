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

#ifndef UTIL_ICONV_H_
#define UTIL_ICONV_H_

#include <stdbool.h>
#include <stdint.h>
#include <wonderful.h>

/**
 * @brief Decode the next character in a Shift-JIS string as an UTF-8 codepoint.
 *
 * @param s Pointer to far pointer to character. Will be modified to point to the next character.
 * @param tbl_bank PSRAM bank in which the Shift-JIS conversion table is loaded.
 * @return int32_t The decoded character, or -1 if invalid.
 */
int32_t iconv_sjis_to_utf8_next(const char __far** s, uint16_t tbl_bank);

#endif /* UTIL_ICONV_H_ */
