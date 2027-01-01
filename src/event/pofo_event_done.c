/* SPDX-License-Identifier: MIT */
#include "pofo_event.h"

/*
 * pofo_event_done: see pofo_event.h. Type 1 or POFO_EV_ALL, else returns 1. Restores each vector that still
 * points to its hook; returns 0, 1 (not installed) or the bits 2 / 4
 * for an INT 10h / INT 16h vector that was not ours and stays as it is.
 * The hooks count as removed (and pofo_event_init works again) only when
 * both vectors were restored.
 */
#asm
    .text
    export _pofo_event_done
_pofo_event_done:
#if !__FIRST_ARG_IN_AX__
    mov bx,sp
    mov ax,2[bx]
#endif
    cmp ax,#1
    je .ed_type
    cmp ax,#$FFFF
    je .ed_type
    mov ax,#1
    ret
.ed_type:
    seg cs
    cmp byte ptr [_pofo_event__hook+15],#0
    jne .ed_go
    mov ax,#1
    ret
.ed_go:
    push ds
    push es
    push si
    xor si,si
    mov ax,#$3510
    int $21
    mov ax,es
    mov cx,cs
    cmp ax,cx
    jne .ed_bad10
    cmp bx,#_pofo_event__h10
    jne .ed_bad10
    seg cs
    mov dx,[_pofo_event__hook]
    seg cs
    mov ds,[_pofo_event__hook+2]
    mov ax,#$2510
    int $21
    jmp .ed_16
.ed_bad10:
    or si,#2
.ed_16:
    mov ax,#$3516
    int $21
    mov ax,es
    mov cx,cs
    cmp ax,cx
    jne .ed_bad16
    cmp bx,#_pofo_event__h16
    jne .ed_bad16
    seg cs
    mov dx,[_pofo_event__hook+4]
    seg cs
    mov ds,[_pofo_event__hook+6]
    mov ax,#$2516
    int $21
    jmp .ed_out
.ed_bad16:
    or si,#4
.ed_out:
    test si,si
    jnz .ed_ret
    seg cs
    mov byte ptr [_pofo_event__hook+15],#0
    seg cs
    mov word ptr [_pofo_event__hook+8],#0
.ed_ret:
    mov ax,si
    pop si
    pop es
    pop ds
    ret
#endasm
