#include "pofo_disk.h"

/*
 * pofo_disk_size(): see pofo_disk.h.
 *
 * INT 61h/08h returns the segment in AX and the size in Kbytes in BX;
 * only BX is used. It changes no other register (checked in the ROM).
 */
#asm
    .text
    export _pofo_disk_size
_pofo_disk_size:
    mov ah,#8
    int 0x61
    mov ax,bx
    ret
#endasm
