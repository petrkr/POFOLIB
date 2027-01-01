#include "pofo_screen.h"

/* INT 61h/AH=11h: AL = count, DL = direction. Arguments (dir, count)
   are read from the stack (dir in AX under __FIRST_ARG_IN_AX__). */

#asm
    .text
    export _pofo_screen_vmove
_pofo_screen_vmove:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,ax
    mov ax,2[bx]
#else
    mov dx,2[bx]
    mov ax,4[bx]
#endif
    mov ah,#0x11
    int 0x61
    ret
#endasm
