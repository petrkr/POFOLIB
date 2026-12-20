#include "smartcable.h"
#include "smartcable_int.h"

#if __FIRST_ARG_IN_AX__
#define SEND_SIZE 2
#else
#define SEND_SIZE 4
#endif

#asm
    .text
    export _smartcable_send
_smartcable_send:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov dx,2[bx]
#endif
    mov cx,SEND_SIZE[bx]
    mov ax,#0x3000
    br _smartcable__call
#endasm
