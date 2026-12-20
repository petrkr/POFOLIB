#include "smartcable.h"
#include "smartcable_int.h"

#if __FIRST_ARG_IN_AX__
#define RECV_SIZE 2
#define RECV_COUNT 4
#else
#define RECV_SIZE 4
#define RECV_COUNT 6
#endif

#asm
    .text
    export _smartcable_receive
_smartcable_receive:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov dx,2[bx]
#endif
    mov cx,RECV_SIZE[bx]
    mov bx,RECV_COUNT[bx]
    export _smartcable__receive_r
_smartcable__receive_r:
    push bx
    push cx
    mov ax,#0x3001
    call _smartcable__call
    pop dx
    pop bx
    cmp cx,dx
    jbe sc_recv_store
    mov cx,dx
sc_recv_store:
    mov [bx],cx
    ret
#endasm
