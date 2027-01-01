#include "pofo_serial.h"

/*
 * pofo_serial_setid(kind, id): see pofo_serial.h.
 *
 * INT 61h/1Bh, AL = 0 stores DL in the serial ID byte (0040:0196), AL = 1
 * in the parallel one (0040:0197). It changes no register. The first
 * argument is in AX under __FIRST_ARG_IN_AX__, else on the stack.
 */
#asm
    .text
    export _pofo_serial_setid
_pofo_serial_setid:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,2[bx]
#else
    mov ax,2[bx]
    mov dx,4[bx]
#endif
    mov ah,#0x1B
    int 0x61
    ret
#endasm
