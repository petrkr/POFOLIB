#include "tiny.h"

/* Bytes pushed before the stack arguments are fetched (SI/DI are only
   saved when the callee has to preserve them). */
#if __CALLER_SAVES__
#define SAVED 0
#else
#define SAVED 4
#endif

char *tiny_str_copy(dst, src)
char *dst;
char *src;
{
#asm
#if !__CALLER_SAVES__
    push si
    push di
#endif
#if __FIRST_ARG_IN_AX__
    mov di,ax
    mov bx,sp
    mov si,[bx+SAVED+2]
#else
    mov bx,sp
    mov di,[bx+SAVED+2]
    mov si,[bx+SAVED+4]
#endif
    push ds
    pop es
    cld
.str_copy_loop:
    lodsb
    stosb
    or al,al
    jnz .str_copy_loop
    mov ax,di
    dec ax
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
#endasm
}
