#include "pofo_rom.h"

/*
 * pofo_rom_app(): see pofo_rom.h.
 *
 * INT 60h/02h with DL = 0FFh returns the application number in AL
 * (AH stays 02h, cleared here). The handler changes nothing else (it
 * only writes the application number on DL <> 0FFh).
 */
#asm
    .text
    export _pofo_rom_app
_pofo_rom_app:
    mov dl,#0xFF
    mov ah,#2
    int 0x60
    xor ah,ah
    ret
#endasm
