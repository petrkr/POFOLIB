/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

void pofo_gfx_clear(pattern)
unsigned int pattern;
{
#asm
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov bx,sp
    mov dx,2[bx]
#endif
#if !__CALLER_SAVES__
    push di
#endif
    mov ax,#$B000
    mov es,ax
    mov di,[_pofo_gfx__tgt]
    mov bx,#64
    cld
.gc_row:
    mov al,dl
    mov ah,al
    mov cx,#15
    rep
    stosw
    xchg dl,dh
    dec bx
    jnz .gc_row
    push ds
    pop es
#if !__CALLER_SAVES__
    pop di
#endif
#endasm
}
