#include "pofo_sound.h"

/*
 * pofo_sound_state(what, state): see pofo_sound.h.
 *
 * INT 61h/18h: AL = 2 * what gets the value into DX (DH cleared first), AL = 2 * what + 1
 * sets it from DL. Query first, then set when state >= 0. Register
 * use as in pofo_sound_effect.
 */
#asm
    .text
    export _pofo_sound_state
_pofo_sound_state:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov cx,2[bx]
#else
    mov ax,2[bx]
    mov cx,4[bx]
#endif
    push bp
#if !__CALLER_SAVES__
    push si
    push di
#endif
    push cx
    push ax
    xor dx,dx
    add al,al
    mov ah,#0x18
    int 0x61
    pop ax
    pop cx
    push dx
    test cx,cx
    js .ss_done
    mov dx,cx
    add al,al
    inc al
    mov ah,#0x18
    int 0x61
.ss_done:
    pop ax
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    pop bp
    ret
#endasm
