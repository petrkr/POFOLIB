#include "pofo_screen.h"

/* INT 61h/AH=2Eh: AL = enable (0 disable, else enable), DX = position
   (DH = row, DL = column) of the 38-character line. Arguments
   (enable, pos) are read from the stack (enable in AX under
   __FIRST_ARG_IN_AX__). */

#asm
    .text
    export _pofo_screen_status_line
_pofo_screen_status_line:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,2[bx]
#else
    mov ax,2[bx]
    mov dx,4[bx]
#endif
    mov ah,#0x2E
    int 0x61
    ret
#endasm
