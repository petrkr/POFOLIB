#include "tiny.h"

/* Byte as two uppercase hex digits, no table: nibble n -> ASCII via
   add 0x90 / daa / adc 0x40 / daa.

   tiny__put_hex2_r (internal register entry, used by tiny_fmt):
     in:  DI = out, AL = value; ES = DS, DF = 0
     out: DI = past the second digit
     clobbers AX, CX */

#asm
    .text
    export _tiny_put_hex2
    export _tiny__put_hex2_r
_tiny_put_hex2:
    mov bx,sp
#if !__CALLER_SAVES__
    push di
#endif
#if __FIRST_ARG_IN_AX__
    mov di,ax
    mov al,2[bx]
#else
    mov di,2[bx]
    mov al,4[bx]
#endif
    push ds
    pop es
    cld
    call _tiny__put_hex2_r
    mov ax,di
#if !__CALLER_SAVES__
    pop di
#endif
    ret
_tiny__put_hex2_r:
    mov ah,al
    mov cl,#4
    shr al,cl
    call .hex_nib
    mov al,ah
    and al,#0x0F
.hex_nib:
    add al,#0x90
    daa
    adc al,#0x40
    daa
    stosb
    ret
#endasm
