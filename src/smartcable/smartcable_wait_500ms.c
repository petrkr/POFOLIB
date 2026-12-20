#include "smartcable.h"
#include "smartcable_int.h"

#asm
    .text
    export _smartcable_wait_500ms
_smartcable_wait_500ms:
    mov ax,#0x3004
    br _smartcable__call0
#endasm
