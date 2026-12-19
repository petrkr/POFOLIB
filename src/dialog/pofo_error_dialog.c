#include "dialog_int.h"

/* pofo_error_dialog(top_left, text): loads the registers of
   pofo__dialog_show (see there) from the stack and jumps to it. */

#if __FIRST_ARG_IN_AX__
#define ERR_TEXT 2
#else
#define ERR_TEXT 4
#endif

#asm
    .text
    export _pofo_error_dialog
_pofo_error_dialog:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov dx,2[bx]
#endif
    mov cx,ERR_TEXT[bx]
    xor bx,bx
    mov ax,#0x1400
    br _pofo__dialog_show
#endasm
