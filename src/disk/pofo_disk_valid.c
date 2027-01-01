#include "pofo_disk.h"

/*
 * pofo_disk_valid(drive): see pofo_disk.h.
 *
 * INT 61h/0Bh reads the boot sector through INT 13h and returns CF set
 * on failure; the ROM restores AX, so the INT 13h error code is lost
 * (the Tech Ref says it is in AH). All other registers survive (checked
 * in the ROM). The argument is in AX under __FIRST_ARG_IN_AX__, else
 * on the stack.
 */
#asm
    .text
    export _pofo_disk_valid
_pofo_disk_valid:
#if !__FIRST_ARG_IN_AX__
    mov bx,sp
    mov ax,2[bx]
#endif
    mov ah,#0x0B
    int 0x61
    sbb ax,ax
    inc ax
    ret
#endasm
