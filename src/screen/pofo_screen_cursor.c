#include "pofo_screen.h"

/* INT 61h/AH=0Fh cursor mode: AL=0 get, AL=1 set with BL = mode. The
   argument is read from the stack (AX under __FIRST_ARG_IN_AX__);
   POFO_SCREEN_GET (-1) selects get, any other value but 0..2 returns
   POFO_INVALID_CURSOR_MODE (-1). BL comes back as the current (get) or
   previous (set) mode and is returned zero-extended. */

#asm
    .text
    export _pofo_screen_cursor
_pofo_screen_cursor:
#if !__FIRST_ARG_IN_AX__
    mov bx,sp
    mov ax,2[bx]
#endif
    mov bx,ax
    mov ax,#0x0F01
    cmp bx,#2
    jbe .cursor_call
    inc bx
    jnz .cursor_bad
    dec ax
.cursor_call:
    int 0x61
    mov al,bl
    xor ah,ah
    ret
.cursor_bad:
    mov ax,#-1
    ret
#endasm
