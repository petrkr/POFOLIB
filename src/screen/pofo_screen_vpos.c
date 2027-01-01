#include "pofo_screen.h"

/* INT 61h/AH=10h get (AL=0) or set (AL=1, DH = row, DL = column)
   virtual screen position; DX comes back as the position before the
   call. POFO_SCREEN_GET (-1) selects get. The argument is read from the
   stack (AX under __FIRST_ARG_IN_AX__). The ROM leaves SI clobbered
   (0171h), saved here unless __CALLER_SAVES__. */

#asm
    .text
    export _pofo_screen_vpos
_pofo_screen_vpos:
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov bx,sp
    mov dx,2[bx]
#endif
    mov ax,#0x1001
    inc dx
    jnz .vpos_set
    dec ax
.vpos_set:
    dec dx
#if !__CALLER_SAVES__
    push si
#endif
    int 0x61
#if !__CALLER_SAVES__
    pop si
#endif
    mov ax,dx
    ret
#endasm
