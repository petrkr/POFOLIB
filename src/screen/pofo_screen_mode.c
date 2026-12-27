#include "pofo_screen.h"

/* INT 61h/AH=0Eh get (AL=0) or set (AL=1, DL = mode) screen mode; DL
   comes back as the current (get) or previous (set) mode and is
   returned zero-extended. POFO_SCREEN_GET (-1) selects get; a set value
   other than 0, 1, 2 or 0x80 returns POFO_INVALID_SCREEN_MODE (-1)
   without calling the ROM. The argument is read from the stack (AX
   under __FIRST_ARG_IN_AX__). */

#asm
    .text
    export _pofo_screen_mode
_pofo_screen_mode:
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov bx,sp
    mov dx,2[bx]
#endif
    mov ax,#0x0E00
    inc dx
    jz .smode_call
    dec dx
    cmp dx,#2
    jbe .smode_set
    cmp dx,#0x80
    jne .smode_bad
.smode_set:
    inc ax
.smode_call:
    int 0x61
    mov al,dl
    xor ah,ah
    ret
.smode_bad:
    mov ax,#-1
    ret
#endasm
