#include "pofo_disk.h"

/*
 * pofo_disk_format(drive): see pofo_disk.h.
 *
 * INT 61h/07h returns CF set and the INT 13h error code in AH on
 * failure. It changes SI (saved here unless __CALLER_SAVES__). The
 * argument is in AX under __FIRST_ARG_IN_AX__, else on the stack.
 */
#asm
    .text
    export _pofo_disk_format
_pofo_disk_format:
#if !__FIRST_ARG_IN_AX__
    mov bx,sp
    mov ax,2[bx]
#endif
#if !__CALLER_SAVES__
    push si
#endif
    mov ah,#7
    int 0x61
    mov al,ah
    sbb ah,ah
    and al,ah
    xor ah,ah
#if !__CALLER_SAVES__
    pop si
#endif
    ret
#endasm
