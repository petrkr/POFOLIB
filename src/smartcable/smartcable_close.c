#include "smartcable.h"
#include "smartcable_int.h"

#asm
    .text
    export _smartcable_close
_smartcable_close:
    mov ax,#0x3003
    br _smartcable__call0
#endasm
