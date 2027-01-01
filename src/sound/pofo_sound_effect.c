#include "pofo_sound.h"

/*
 * pofo_sound_effect(what): see pofo_sound.h.
 *
 * INT 61h/15h, AL = what. The tech reference documents no register
 * use, so BP is always saved, SI and DI unless __CALLER_SAVES__. The
 * argument is in AX under __FIRST_ARG_IN_AX__, else on the stack.
 */
#asm
    .text
    export _pofo_sound_effect
_pofo_sound_effect:
#if !__FIRST_ARG_IN_AX__
    mov bx,sp
    mov ax,2[bx]
#endif
    push bp
#if !__CALLER_SAVES__
    push si
    push di
#endif
    mov ah,#0x15
    int 0x61
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    pop bp
    ret
#endasm
