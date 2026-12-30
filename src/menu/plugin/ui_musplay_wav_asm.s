/**
 * Copyright (c) 2024 Adrian Siekierka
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

#include <wonderful.h>
#include <ws.h>

    .arch   i186
    .code16
    .intel_syntax noprefix

#define POSITION_COUNTER_INCR_LOW 0x18
#define POSITION_COUNTER_INCR_HIGH 0x1A
#define POSITION_COUNTER_LOW 0x1C
#define POSITION_COUNTER_HIGH 0x1E
#define POSITION_COUNTER_MASK_XOR 0x14
#define POSITION_COUNTER_START 0x15
#define POSITION_COUNTER_MASK_AND 0x16
#define POSITION_COUNTER_MASK_OR 0x17

.macro fetch_next_sample_pointer
	mov ax, word ptr [POSITION_COUNTER_INCR_LOW]
	add word ptr [POSITION_COUNTER_LOW], ax

	mov ax, word ptr [POSITION_COUNTER_HIGH]
	mov bx, ax
	adc ax, word ptr [POSITION_COUNTER_INCR_HIGH]
	mov word ptr [POSITION_COUNTER_HIGH], ax
	shr bx, 3
	add bh, byte ptr [POSITION_COUNTER_START]
	mov ax, word ptr [POSITION_COUNTER_MASK_AND]
	and bl, al
	or bl, ah
.endm

    .section .fartext.s.ui_wavplay_asm, "ax"
    .global ui_wavplay_irq_8_mono
ui_wavplay_irq_8_mono:
	// read next audio byte
	push ax
	push bx
	push ds

	mov bx, 0x0000
	mov ds, bx

	fetch_next_sample_pointer
	mov al, byte ptr [bx]
	xor al, byte ptr [POSITION_COUNTER_MASK_XOR]
	out 0x89, al

	mov al, 0x80
	out 0xB6, al

    pop ds
	pop bx
	pop ax
	iret

    .section .fartext.s.ui_wavplay_asm, "ax"
    .global ui_wavplay_irq_8_mono_24khz
ui_wavplay_irq_8_mono_24khz:
	// read next audio byte
	push ax
	push bx
	push ds

	mov bx, 0x0000
	mov ds, bx

	fetch_next_sample_pointer
	mov al, byte ptr [bx]
	xor al, byte ptr [POSITION_COUNTER_MASK_XOR]
	out 0x89, al

	.rept 5
	wait
	.endr

	fetch_next_sample_pointer
	mov al, byte ptr [bx]
	xor al, byte ptr [POSITION_COUNTER_MASK_XOR]
	out 0x89, al

	mov al, 0x80
	out 0xB6, al

    pop ds
	pop bx
	pop ax
	iret
