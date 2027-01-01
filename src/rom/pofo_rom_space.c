#include "pofo_rom.h"

/*
 * pofo_rom_space(state): see pofo_rom.h.
 *
 * INT 61h/24h: AL = 0 gets, AL = 1 sets DX (DL ROM state, DH CCM
 * state); both return the previous state in DX. A set with an invalid
 * value has side effects in the ROM, so state = -1 selects AL = 0.
 * The service leaves SI, DI and BP alone (checked in the ROM). The
 * argument is in AX under __FIRST_ARG_IN_AX__, else on the stack.
 */
#asm
    .text
    export _pofo_rom_space
_pofo_rom_space:
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov bx,sp
    mov dx,2[bx]
#endif
    mov ax,#0x2401
    test dx,dx
    jns .sp_set
    dec ax
.sp_set:
    int 0x61
    mov ax,dx
    ret
#endasm
