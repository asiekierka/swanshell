/**
 * Copyright (c) 2022, 2023, 2024 Adrian Siekierka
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

#ifndef _INPUT_H_
#define _INPUT_H_

#include <stdbool.h>
#include <stdint.h>
#include <ws.h>

/**
 * Keys pressed before the last input_update() call.
 */
extern uint16_t input_pressed;
/**
 * Keys held before the last input_update() call.
 */
extern uint16_t input_held;
/**
 * Keys released before the last input_update() call.
 */
extern uint16_t input_released;

#define KEY_UP WS_KEY_X1
#define KEY_DOWN WS_KEY_X3
#define KEY_LEFT WS_KEY_X4
#define KEY_RIGHT WS_KEY_X2

#define KEY_AUP WS_KEY_Y1
#define KEY_ADOWN WS_KEY_Y3
#define KEY_ALEFT WS_KEY_Y4
#define KEY_ARIGHT WS_KEY_Y2

#define KEY_PCV2_ESC WS_KEY_START
#define KEY_PCV2_PASS WS_KEY_B
#define KEY_PCV2_CIRCLE WS_KEY_A
#define KEY_PCV2_CLEAR (1 << 12)
/**
 * Third action button in vertical mode; mapped to X1
 */
#define KEY_VERT_Y (1 << 13)
/**
 * Fourth action button in vertical mode; mapped to X2
 */
#define KEY_VERT_X (1 << 14)

#define KEY_BIT_MIN 1
#define KEY_BIT_MAX 14
#define KEY_BIT_COUNT ((KEY_BIT_MAX) - (KEY_BIT_MIN) + 1)

/**
 * Helper function - scans for key input during VBlank.
 */
void input_vblank_handler(void);
/**
 * Clear all key input state.
 */
void input_reset(void);
/**
 * Update public key input state with scanned information.
 */
void input_update(void);
/**
 * Wait until no key is pressed anymore.
 */
void input_wait_clear(void);
/**
 * Wait until the specified key, or key combination. is pressed.
 */
void input_wait_key(uint16_t key);
/**
 * Wait until any key is pressed.
 */
void input_wait_any_key(void);

#endif /* _INPUT_H_ */
