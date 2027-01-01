#include "pofo_sound.h"

/*
 * pofo_sound_tone(code, len10ms): see pofo_sound.h.
 *
 * INT 61h/16h, DL = code, CX = length. Register use as in
 * pofo_sound_effect.
 */
#asm
    .text
    export _pofo_sound_tone
_pofo_sound_tone:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,ax
    mov cx,2[bx]
#else
    mov dx,2[bx]
    mov cx,4[bx]
#endif
    push bp
#if !__CALLER_SAVES__
    push si
    push di
#endif
    mov ah,#0x16
    int 0x61
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    pop bp
    ret
#endasm
