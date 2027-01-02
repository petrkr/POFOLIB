#include "pofo_screen.h"

/* INT 10h/AH=02h set cursor position: DX = POFO_COORD(row, col)
   (DH = row, DL = column), page 0 (BH). */
#asm
    .text
    export _pofo_screen_goto
_pofo_screen_goto:
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov bx,sp
    mov dx,2[bx]
#endif
    mov ah,#$02
    mov bx,#7
    int $10
    ret
#endasm
