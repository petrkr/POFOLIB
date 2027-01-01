#include "pofo_rom.h"

/*
 * pofo_rom_power(state): see pofo_rom.h.
 *
 * INT 61h/26h AL = 1 sets the state from DL and returns the previous
 * one in DL; DL = 0FFh changes nothing, so state = -1 is the query-only
 * case. The ROM only ever sets flag bits (1 = bit 1, 2 = bit 0, read
 * back as 2 only with both set), so only 0 clears them and 2 needs 1
 * first: a set calls the service with 0, 1, .. state in turn. The
 * service changes only AX and DL (checked in the ROM), so BX and CX
 * survive; the first call returns the previous state. SI, DI and
 * BP are left alone as well. The argument is in AX under
 * __FIRST_ARG_IN_AX__, else on the stack.
 */
#asm
    .text
    export _pofo_rom_power
_pofo_rom_power:
#if __FIRST_ARG_IN_AX__
    mov cx,ax
#else
    mov bx,sp
    mov cx,2[bx]
#endif
    mov dx,cx
    test cx,cx
    js .pw_first
    xor dx,dx
.pw_first:
    mov ax,#0x2601
    int 0x61
    mov bl,dl
    test cx,cx
    js .pw_done
    xor bh,bh
.pw_loop:
    inc bh
    cmp bh,cl
    ja .pw_done
    mov dl,bh
    mov ax,#0x2601
    int 0x61
    jmp .pw_loop
.pw_done:
    mov al,bl
    xor ah,ah
    ret
#endasm
