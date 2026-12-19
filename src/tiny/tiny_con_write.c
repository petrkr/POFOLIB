#include "tiny.h"

void tiny_con_write(text, length)
char *text;
unsigned int length;
{
#asm
#if __FIRST_ARG_IN_AX__
    mov dx,ax
    mov bx,sp
    mov cx,2[bx]
#else
    mov bx,sp
    mov dx,2[bx]
    mov cx,4[bx]
#endif
    mov bx,#1
    mov ah,#$40
    int $21
#endasm
}
