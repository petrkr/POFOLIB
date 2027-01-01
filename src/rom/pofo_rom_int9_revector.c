#include "pofo_rom.h"

/*
 * pofo_rom_int9_revector(state): see pofo_rom.h.
 *
 * INT 61h/20h AL=0 returns the state in DL (0 disabled, 1 enabled);
 * AL=1 sets it from DL. Query first, then set when state >= 0. The
 * tech reference documents no register use, so everything but the
 * segment registers and SP is assumed clobbered: BP always, SI and DI
 * unless __CALLER_SAVES__. The argument is in AX under
 * __FIRST_ARG_IN_AX__, else on the stack.
 */
#asm
    .text
    export _pofo_rom_int9_revector
_pofo_rom_int9_revector:
#if __FIRST_ARG_IN_AX__
    mov cx,ax
#else
    mov bx,sp
    mov cx,2[bx]
#endif
    push bp
#if !__CALLER_SAVES__
    push si
    push di
#endif
    push cx
    mov ax,#0x2000
    int 0x61
    pop cx
    xor dh,dh
    push dx
    test cx,cx
    js .r9_done
    mov dx,cx
    mov ax,#0x2001
    int 0x61
.r9_done:
    pop ax
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    pop bp
    ret
#endasm
