#include "pofo_rom.h"

/*
 * pofo_rom_off(): INT 61h/2Dh, see pofo_rom.h. The ROM saves and
 * restores all registers around the power-down.
 */
#asm
    .text
    export _pofo_rom_off
_pofo_rom_off:
    mov ah,#0x2D
    int 0x61
    ret
#endasm
