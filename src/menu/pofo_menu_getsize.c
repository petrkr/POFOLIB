#include "pofo_menu.h"

/*
 * pofo_menu_getsize(top_left, text, values, bottom_right_out): size of
 * the box INT 60h/AH=0Fh draws (see pofo_menu.h).
 *
 * Computed here instead of calling INT 60h/AH=10h: with values, AH=10h
 * sizes the box as max(item + value + 1, title + 1) + 4 columns while
 * AH=0Fh draws max(title, items) + value + 5, so a title longer than the
 * items made AH=10h too narrow (traced in the ROM code, tested in MAME).
 * The AH=0Fh geometry:
 *   m = max(strlen(title), strlen(items)), n = number of items,
 *   right  = left + m + 3                    without values,
 *   right  = left + m + max(strlen(values)) + 4   with values,
 *   bottom = top + n + 1,
 *   bytes  = (bottom - top + 1) * (right - left + 1).
 * (The ROM counts control characters below 20h in values as 2 columns;
 * not done here.)
 *
 * Arguments are read from the stack (top_left from AX under
 * __FIRST_ARG_IN_AX__); only AX, BX, CX, DX are used, so no register
 * saving in either convention. DL = m (or the longest value while
 * scanning values), DH = n, AH = value part
 * (DH starts at -1: the title is counted as a string).
 */

#if __FIRST_ARG_IN_AX__
#define GETSIZE_TEXT 2
#define GETSIZE_VALUES 4
#define GETSIZE_OUT 6
#else
#define GETSIZE_TEXT 4
#define GETSIZE_VALUES 6
#define GETSIZE_OUT 8
#endif

#asm
    .text
    export _pofo_menu_getsize
_pofo_menu_getsize:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    push ax
#else
    push 2[bx]
#endif
    push GETSIZE_OUT[bx]
    push GETSIZE_VALUES[bx]
    mov bx,GETSIZE_TEXT[bx]
    mov dx,#0xFF00
    call .gs_len
    call .gs_take
    pop bx
    mov ah,#3
    test bx,bx
    jz .gs_calc
    push dx
    xor dl,dl
    call .gs_max
    mov ah,dl
    pop dx
    add ah,#4
.gs_calc:
    add dl,ah
    pop bx
    pop cx
    add cx,dx
    inc ch
    mov [bx],cx
    mov al,dl
    inc ax
    add dh,#2
    mul dh
    ret

! Strings at BX up to an empty one: DL = max(DL, longest), DH += count.
! The title goes in through .gs_take (counted even when empty).
.gs_max:
    call .gs_len
    jcxz .gs_ret
.gs_take:
    inc dh
    cmp cl,dl
    jbe .gs_max
    mov dl,cl
    jmp .gs_max

! CX = length of the string at BX, BX past its terminator; uses AL.
.gs_len:
    mov cx,#-1
.gs_len_next:
    inc cx
    mov al,[bx]
    inc bx
    test al,al
    jnz .gs_len_next
.gs_ret:
    ret
#endasm
