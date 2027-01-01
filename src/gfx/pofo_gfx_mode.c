/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

/* INT 10h/AH=00h: AL=04h graphics, AL=07h text. */
void pofo_gfx_mode(on)
int on;
{
#asm
#if __FIRST_ARG_IN_AX__
    mov bx,ax
#else
    mov bx,sp
    mov bx,2[bx]
#endif
    mov ax,#$0004
    test bx,bx
    jnz .gm_go
    mov al,#7
.gm_go:
    int $10
#endasm
}
