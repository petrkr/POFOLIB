#include "pofo_serial.h"

/*
 * pofo_serial_id(): see pofo_serial.h.
 *
 * INT 61h/1Ah returns AH = ID and AL = 0FFh if a peripheral is present
 * (bit 0x20 of port 8051h); otherwise it leaves AX alone, so AX is
 * cleared first (the Tech Ref says AL = 0 then). The service changes no
 * other register (checked in the ROM).
 */
#asm
    .text
    export _pofo_serial_id
_pofo_serial_id:
    xor ax,ax
    mov ah,#0x1A
    int 0x61
    test al,al
    jnz .si_ok
    mov ax,#-1
    ret
.si_ok:
    mov al,ah
    xor ah,ah
    ret
#endasm
