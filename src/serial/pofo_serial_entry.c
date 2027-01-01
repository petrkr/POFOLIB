#include "pofo_serial.h"

/*
 * pofo_serial_entry(entry, valuep): see pofo_serial.h.
 *
 * INT 61h/1Ch, AL = 1, BH = entry; returns BL = value and DX = port (for
 * an entry outside 4..9 it returns nothing and leaves BX and DX as
 * they were). The service keeps AX, CX, SI, DI and BP (checked in the
 * ROM). The first argument is in AX under __FIRST_ARG_IN_AX__, else on
 * the stack.
 */
#asm
    .text
    export _pofo_serial_entry
_pofo_serial_entry:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov cx,2[bx]
    mov bh,al
#else
    mov cx,4[bx]
    mov bh,2[bx]
#endif
    mov ax,#0x1C01
    int 0x61
    mov al,bl
    mov bx,cx
    mov [bx],al
    mov ax,dx
    ret
#endasm
