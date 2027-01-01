#include "pofo_rom.h"

/*
 * pofo_rom_refresh_state(state): see pofo_rom.h.
 *
 * INT 61h/1Fh: AL = 0 gets the state in DX (DH NMI, DL key, each 0/1),
 * AL = 1 sets it from DX and returns nothing, so query first, then set.
 * A byte with bit 7 set is left unchanged by the ROM, so state = -1
 * makes the set call harmless as the query-only case. The service leaves
 * SI, DI and BP alone (checked in the ROM). The argument is in AX under
 * __FIRST_ARG_IN_AX__, else on the stack.
 */
#asm
    .text
    export _pofo_rom_refresh_state
_pofo_rom_refresh_state:
#if __FIRST_ARG_IN_AX__
    mov cx,ax
#else
    mov bx,sp
    mov cx,2[bx]
#endif
    push cx
    mov ax,#0x1F00
    int 0x61
    pop cx
    push dx
    mov dx,cx
    mov ax,#0x1F01
    int 0x61
    pop ax
    ret
#endasm
