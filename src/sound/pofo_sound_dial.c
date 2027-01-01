#include "pofo_sound.h"

/*
 * pofo_sound_dial(digits): see pofo_sound.h.
 *
 * INT 61h/17h, DS:SI = string, CX = its length (counted here with
 * repne scasb on ES = DS). Register use as in pofo_sound_effect; DI is
 * used for the count, so it is saved unless __CALLER_SAVES__.
 */
#asm
    .text
    export _pofo_sound_dial
_pofo_sound_dial:
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov bx,sp
    mov dx,2[bx]
#endif
    push bp
#if !__CALLER_SAVES__
    push si
    push di
#endif
    mov si,dx
    mov di,dx
    push ds
    pop es
    xor ax,ax
    mov cx,#-1
    cld
    repne
    scasb
    not cx
    dec cx
    mov ah,#0x17
    int 0x61
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    pop bp
    ret
#endasm
