#include "smartcable.h"
#include "smartcable_int.h"

#asm
    .text
    export _smartcable_open
_smartcable_open:
    mov ax,#0x3002
    br _smartcable__call0
#endasm
