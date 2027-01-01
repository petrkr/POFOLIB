#include "pofo_serial.h"

/*
 * pofo_serial_params(): see pofo_serial.h.
 *
 * INT 61h/19h ignores DX (it always uses port 0) and calls INT 14h with
 * AH = 0FCh: AH = 0 and AL = parameters, else AH = 80h. It leaves all
 * registers alone (checked in the ROM).
 */
#asm
    .text
    export _pofo_serial_params
_pofo_serial_params:
    mov ah,#0x19
    int 0x61
    test ah,ah
    jz .sp_ok
    mov ax,#-1
.sp_ok:
    ret
#endasm
