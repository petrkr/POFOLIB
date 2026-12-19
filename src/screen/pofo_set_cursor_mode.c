#include "pofo_screen.h"

/* INT 61h/AH=0Fh AL=1 cursor mode. The argument is read from the stack
   (AX under __FIRST_ARG_IN_AX__); anything but 0..2 returns
   POFO_INVALID_CURSOR_MODE (-1). The previous mode comes back in BL and
   is returned zero-extended. */

#asm
    .text
    export _pofo_set_cursor_mode
_pofo_set_cursor_mode:
#if !__FIRST_ARG_IN_AX__
    mov bx,sp
    mov ax,2[bx]
#endif
    cmp ax,#2
    ja .cursor_bad
    mov bx,ax
    mov ax,#0x0F01
    int 0x61
    mov al,bl
    xor ah,ah
    ret
.cursor_bad:
    mov ax,#-1
    ret
#endasm
