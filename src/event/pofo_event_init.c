/* SPDX-License-Identifier: MIT */
#include "pofo_event.h"

/*
 * pofo_event_init: see pofo_event.h. Saves the old INT 10h / INT 16h
 * vectors and the program's DS in the hook state (pofo_event__hook.c)
 * and points both vectors to the hooks (DS:DX = CS:hook for INT 21h
 * AH=25h). Returns 0, or nonzero for an unknown type, a NULL handler or
 * hooks already installed (nothing changes).
 */
#asm
    .text
    export _pofo_event_init
_pofo_event_init:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov cx,2[bx]
#else
    mov ax,2[bx]
    mov cx,4[bx]
#endif
    cmp ax,#1
    jne .ei_again
    test cx,cx
    jz .ei_again
    seg cs
    cmp byte ptr [_pofo_event__hook+15],#0
    jne .ei_again
    push ds
    push es
    seg cs
    mov [_pofo_event__hook+8],cx
    mov ax,ds
    seg cs
    mov [_pofo_event__hook+10],ax
    seg cs
    mov byte ptr [_pofo_event__hook+12],#0
    seg cs
    mov byte ptr [_pofo_event__hook+14],#0
    mov ax,#$3510
    int $21
    seg cs
    mov [_pofo_event__hook],bx
    seg cs
    mov [_pofo_event__hook+2],es
    mov ax,#$3516
    int $21
    seg cs
    mov [_pofo_event__hook+4],bx
    seg cs
    mov [_pofo_event__hook+6],es
    push cs
    pop ds
    mov dx,#_pofo_event__h10
    mov ax,#$2510
    int $21
    mov dx,#_pofo_event__h16
    mov ax,#$2516
    int $21
    seg cs
    mov byte ptr [_pofo_event__hook+15],#1
    pop es
    pop ds
    xor ax,ax
    ret
.ei_again:
    mov ax,#1
    ret
#endasm
