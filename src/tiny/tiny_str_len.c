#include "tiny.h"

unsigned int tiny_str_len(text)
char *text;
{
#asm
#if __FIRST_ARG_IN_AX__
    mov bx,ax
#else
    mov bx,sp
    mov bx,2[bx]
#endif
    mov cx,bx
.str_len_loop:
    cmp byte ptr [bx],#0
    je .str_len_done
    inc bx
    jmp .str_len_loop
.str_len_done:
    mov ax,bx
    sub ax,cx
#endasm
}
