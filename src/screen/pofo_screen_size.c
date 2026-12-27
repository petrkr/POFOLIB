#include "pofo_screen.h"

/* INT 61h/AH=0Dh get screen size: AX = physical size (always 8x40 on
   the LCD), DX = logical size (8x40 in Normal mode, 25x80 in Static and
   Tracked PC mode), row count in the high byte, column count in the low
   byte. The logical size is returned. */

#asm
    .text
    export _pofo_screen_size
_pofo_screen_size:
    mov ah,#0x0D
    int 0x61
    mov ax,dx
    ret
#endasm
