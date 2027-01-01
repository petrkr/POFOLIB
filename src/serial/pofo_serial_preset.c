#include "pofo_serial.h"

/*
 * pofo_serial_preset(entry, port, value): see pofo_serial.h.
 *
 * INT 61h/1Ch, AL = 0, BH = entry, BL = value, DX = port. Each entry
 * takes 3 bytes at 0040:01A3 + 3 * entry (value, port). CX is cleared
 * because the ROM allows the reserved entries 0..3 only for CX = 5858h.
 * The service keeps AX, CX, SI, DI and BP (checked in the ROM). The
 * first argument is in AX under __FIRST_ARG_IN_AX__, else on the
 * stack.
 */
#asm
    .text
    export _pofo_serial_preset
_pofo_serial_preset:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,2[bx]
    mov bl,4[bx]
    mov bh,al
#else
    mov dx,4[bx]
    mov ah,2[bx]
    mov bl,6[bx]
    mov bh,ah
#endif
    xor cx,cx
    mov ax,#0x1C00
    int 0x61
    ret
#endasm
