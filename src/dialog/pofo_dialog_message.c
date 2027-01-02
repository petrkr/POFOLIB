#include "dialog_int.h"

/* pofo_dialog_message(top_left, text, title): loads the registers of
   pofo__dialog_show (see there) from the stack and jumps to it. */

#if __FIRST_ARG_IN_AX__
#define MSG_TEXT 2
#define MSG_TITLE 4
#else
#define MSG_TEXT 4
#define MSG_TITLE 6
#endif

#asm
    .text
    export _pofo_dialog_message
_pofo_dialog_message:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov dx,2[bx]
#endif
    mov cx,MSG_TEXT[bx]
    mov bx,MSG_TITLE[bx]
    mov ax,#0x1200
    br _pofo__dialog_show
#endasm
