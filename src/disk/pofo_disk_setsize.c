#include "pofo_disk.h"

/*
 * pofo_disk_setsize(kb): see pofo_disk.h.
 *
 * INT 61h/09h takes the size in BX; on success it reboots, on error it
 * returns the maximum size in BX (CF is cleared by the ROM, so BX is
 * the only result). The argument is in AX under __FIRST_ARG_IN_AX__,
 * else on the stack.
 */
#asm
    .text
    export _pofo_disk_setsize
_pofo_disk_setsize:
#if __FIRST_ARG_IN_AX__
    mov bx,ax
#else
    mov bx,sp
    mov bx,2[bx]
#endif
    mov ah,#9
    int 0x61
    mov ax,bx
    ret
#endasm
