#include "tiny.h"

/* Bytes pushed before the stack arguments are fetched (SI/DI are only
   saved when the callee has to preserve them). */
#if __CALLER_SAVES__
#define SAVED 0
#else
#define SAVED 4
#endif

void tiny_mem_copy(dst, src, count)
char *dst;
char *src;
unsigned int count;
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
    mov cx,[bx+SAVED+4]
#else
    mov bx,sp
    mov di,[bx+SAVED+2]
    mov si,[bx+SAVED+4]
    mov cx,[bx+SAVED+6]
#endif
    push ds
    pop es
    cld
    rep
    movsb
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
#endasm
}
