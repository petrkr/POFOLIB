#include "pofo_menu.h"

/*
 * pofo_menu_getsize: INT 60h/AH=10h, returns size in bytes (BX) and the
 * bottom-right corner (CX, stored to *bottom_right_out).
 *
 * Arguments are read straight from the stack; no static copies. The out
 * pointer is pushed before the INT because the ROM returns in BX/CX.
 */

#if __FIRST_ARG_IN_AX__
#define GETSIZE_TEXT 2
#define GETSIZE_DEFAULTS 4
#define GETSIZE_OUT 6
#else
#define GETSIZE_TEXT 4
#define GETSIZE_DEFAULTS 6
#define GETSIZE_OUT 8
#endif

#asm
    .text
    export _pofo_menu_getsize
_pofo_menu_getsize:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov dx,2[bx]
#endif
#if !__CALLER_SAVES__
    push si
    push di
#endif
    push es
    push ds
    pop es
    push GETSIZE_OUT[bx]
    mov si,GETSIZE_TEXT[bx]
    mov di,GETSIZE_DEFAULTS[bx]
    test di,di
    jnz .getsize_es
    dec di
.getsize_es:
    mov ax,#0x1000
    xor bx,bx
    int 0x60
    mov ax,bx
    pop bx
    mov [bx],cx
    pop es
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    ret
#endasm
