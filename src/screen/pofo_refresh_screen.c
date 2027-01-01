#include "pofo_screen.h"

/* INT 61h/AH=12h: copies VRAM to the LCD. No input, no output. */

#asm
    .text
    export _pofo_refresh_screen
_pofo_refresh_screen:
    mov ah,#0x12
    int 0x61
    ret
#endasm
