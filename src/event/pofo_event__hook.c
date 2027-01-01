/* SPDX-License-Identifier: MIT */

/*
 * pofo_event__hook: INT 10h / INT 16h hooks and their state (internal).
 *
 * Everything lives in the code segment and is addressed with CS
 * overrides: the hooks run with the interrupted program's registers, and
 * in programs started through pofo_crt0 DS = CS + __segoff is not CS.
 *
 * State block, at _pofo_event__hook (offsets are used by the other
 * objects of this module, keep them in sync):
 *    0  old INT 10h vector (offset, segment)
 *    4  old INT 16h vector (offset, segment)
 *    8  handler function pointer, 0 = none
 *   10  program's DS, saved at init
 *   12  INT 16h nesting depth (byte)
 *   13  video mode at the outermost INT 16h entry (byte)
 *   14  handler running (byte)
 *   15  hooks installed (byte)
 *
 * h16 (INT 16h): counts the nesting depth, remembers the video mode on
 * the outermost entry and returns the flags of the ROM call (ZF of
 * AH=01h).
 *
 * h10 (INT 10h): AH=00h with AL = the remembered mode, inside an INT 16h
 * and with a handler set: the ROM restores the program's video mode
 * after running one of its own applications inside the program's INT
 * 16h. The call is chained first, then the handler runs with
 * POFO_EV_SCREEN_MODE (a pofo_event_t holding the mode, built on the interrupted stack), with DS = ES = the program's
 * DS and interrupts on. All registers are saved around it. Anything
 * else is passed on to the old vector.
 */
#include "pofo_event.h"

#asm
    .text
    export _pofo_event__hook
    export _pofo_event__h10
    export _pofo_event__h16
_pofo_event__hook:
    .word 0,0
    .word 0,0
    .word 0
    .word 0
    .byte 0
    .byte 0
    .byte 0
    .byte 0

_pofo_event__h16:
    seg cs
    cmp byte ptr [_pofo_event__hook+12],#0
    jne .h16_nest
    push ax
    push ds
    mov ax,#$40
    mov ds,ax
    mov al,[$49]
    seg cs
    mov [_pofo_event__hook+13],al
    pop ds
    pop ax
.h16_nest:
    seg cs
    inc byte ptr [_pofo_event__hook+12]
    pushf
    seg cs
    call far [_pofo_event__hook+4]
    pushf
    seg cs
    dec byte ptr [_pofo_event__hook+12]
    push bp
    mov bp,sp
    push ax
    mov ax,2[bp]
    mov 8[bp],ax
    pop ax
    pop bp
    add sp,#2
    iret

_pofo_event__h10:
    test ah,ah
    jnz .h10_pass
    seg cs
    cmp byte ptr [_pofo_event__hook+12],#0
    je .h10_pass
    seg cs
    cmp al,[_pofo_event__hook+13]
    jne .h10_pass
    seg cs
    cmp word ptr [_pofo_event__hook+8],#0
    je .h10_pass
    seg cs
    cmp byte ptr [_pofo_event__hook+14],#0
    jne .h10_pass
    pushf
    seg cs
    call far [_pofo_event__hook]
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push ds
    push es
    seg cs
    mov byte ptr [_pofo_event__hook+14],#1
    seg cs
    mov ax,[_pofo_event__hook+10]
    mov ds,ax
    mov es,ax
    sti
    cld
    seg cs
    mov al,[_pofo_event__hook+13]
    xor ah,ah
    push ax
    mov ax,sp
#if !__FIRST_ARG_IN_AX__
    push ax
#endif
    seg cs
    call [_pofo_event__hook+8]
#if !__FIRST_ARG_IN_AX__
    inc sp
    inc sp
#endif
    inc sp
    inc sp
    cli
    seg cs
    mov byte ptr [_pofo_event__hook+14],#0
    pop es
    pop ds
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    iret
.h10_pass:
    seg cs
    jmp far [_pofo_event__hook]
#endasm
