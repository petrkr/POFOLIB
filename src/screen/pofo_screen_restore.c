#include "pofo_screen.h"

/* INT 60h/AH=08h Screen Save/Restore. Arguments are read from the stack
   (top_left from AX under __FIRST_ARG_IN_AX__), so no static copies.
   DX = top-left, CX = bottom-right, SI = buffer, BX = 0. */

#if __FIRST_ARG_IN_AX__
#define SCR_BOTTOM 2
#define SCR_BUFFER 4
#else
#define SCR_BOTTOM 4
#define SCR_BUFFER 6
#endif

#asm
    .text
    export _pofo_screen_restore
_pofo_screen_restore:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov dx,2[bx]
#endif
#if !__CALLER_SAVES__
    push si
#endif
    mov cx,SCR_BOTTOM[bx]
    mov si,SCR_BUFFER[bx]
    mov ax,#0x0802
    xor bx,bx
    int 0x60
#if !__CALLER_SAVES__
    pop si
#endif
    ret
#endasm
