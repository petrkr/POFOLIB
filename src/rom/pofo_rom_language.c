#include "pofo_rom.h"

/*
 * pofo_rom_language(state): see pofo_rom.h.
 *
 * INT 61h/28h AL = 1 sets the languages from DX (DH text, DL keyboard)
 * and returns the previous ones in DX; a byte with bit 7 set is left
 * unchanged, so state = -1 is the query-only case in a single call.
 * The service leaves SI, DI and BP alone (checked in the ROM). The
 * argument is in AX under __FIRST_ARG_IN_AX__, else on the stack.
 */
#asm
    .text
    export _pofo_rom_language
_pofo_rom_language:
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov bx,sp
    mov dx,2[bx]
#endif
    mov ax,#0x2801
    int 0x61
    mov ax,dx
    ret
#endasm
