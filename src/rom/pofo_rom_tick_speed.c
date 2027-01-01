#include "pofo_rom.h"

/*
 * pofo_rom_tick_speed(state): see pofo_rom.h.
 *
 * INT 61h/1Eh: AL = 0 gets the speed in BX, AL = 1 sets it from BX
 * (0 = 128 s, 1 = 1 s) and returns nothing, so query first, then set.
 * BX = -1 changes nothing in the ROM, which makes the set call harmless
 * as the query-only case. The service leaves SI, DI and BP alone
 * (checked in the ROM). The argument is in AX under __FIRST_ARG_IN_AX__,
 * else on the stack.
 */
#asm
    .text
    export _pofo_rom_tick_speed
_pofo_rom_tick_speed:
#if __FIRST_ARG_IN_AX__
    mov cx,ax
#else
    mov bx,sp
    mov cx,2[bx]
#endif
    push cx
    mov ax,#0x1E00
    int 0x61
    pop cx
    push bx
    mov bx,cx
    mov ax,#0x1E01
    int 0x61
    pop ax
    ret
#endasm
