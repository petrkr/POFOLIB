#include "tiny.h"

/* Unsigned decimal, no leading zeros ("0" for zero), by repeated DIV by
   10 (the 8086 instruction, no libc helper). Digits are pushed, then
   popped in order.

   tiny__put_udec_r (internal register entry, used by tiny_fmt):
     in:  DI = out, AX = value; ES = DS, DF = 0
     out: DI = past the last digit
     clobbers AX, BX, CX, DX */

#asm
    .text
    export _tiny_put_udec
    export _tiny__put_udec_r
_tiny_put_udec:
    mov bx,sp
#if !__CALLER_SAVES__
    push di
#endif
#if __FIRST_ARG_IN_AX__
    mov di,ax
    mov ax,2[bx]
#else
    mov di,2[bx]
    mov ax,4[bx]
#endif
    push ds
    pop es
    cld
    call _tiny__put_udec_r
    mov ax,di
#if !__CALLER_SAVES__
    pop di
#endif
    ret
_tiny__put_udec_r:
    xor cx,cx
    mov bx,#10
.udec_div:
    xor dx,dx
    div bx
    push dx
    inc cx
    test ax,ax
    jnz .udec_div
.udec_out:
    pop ax
    add al,#0x30
    stosb
    loop .udec_out
    ret
#endasm
