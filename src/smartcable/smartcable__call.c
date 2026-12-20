#include "smartcable.h"
#include "smartcable_int.h"

#asm
    .text
    export _smartcable__call0
_smartcable__call0:
    xor cx,cx
    xor dx,dx
    export _smartcable__call
_smartcable__call:
#if !__CALLER_SAVES__
    push si
    push di
#endif
    push ds
    int 0x61
    pop ds
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    mov al,dl
    xor ah,ah
    ret
#endasm
