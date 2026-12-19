#include "tiny.h"

/* tiny_fmt(out, format, ...) in asm. DI = out, SI = format, BP = pointer
   to the next variadic argument (all variadic arguments, and under
   __FIRST_ARG_IN_AX__ also format, are on the stack). ES = DS, DF = 0.
   BX/CX/DX are scratch (tiny__put_*_r clobber them).
   Unknown conversion (including "%%") emits the character itself; a
   format ending in '%' just ends. Returns a pointer to the terminator. */

#asm
    .text
    export _tiny_fmt
_tiny_fmt:
    mov bx,sp
#if !__CALLER_SAVES__
    push si
    push di
#endif
    push bp
#if __FIRST_ARG_IN_AX__
    mov di,ax
    mov si,2[bx]
    lea bp,4[bx]
#else
    mov di,2[bx]
    mov si,4[bx]
    lea bp,6[bx]
#endif
    push ds
    pop es
    cld
.fmt_next:
    lodsb
    test al,al
    jz .fmt_done
    cmp al,#0x25
    jne .fmt_put
    lodsb
    test al,al
    jz .fmt_done
    cmp al,#0x73
    je .fmt_s
    cmp al,#0x75
    je .fmt_u
    cmp al,#0x64
    je .fmt_d
    cmp al,#0x78
    je .fmt_x
    cmp al,#0x69
    je .fmt_i
.fmt_put:
    stosb
    jmp .fmt_next
.fmt_s:
    mov bx,si
    mov si,[bp]
    inc bp
    inc bp
.fmt_sc:
    lodsb
    stosb
    test al,al
    jnz .fmt_sc
    dec di
    mov si,bx
    jmp .fmt_next
.fmt_d:
    mov ax,[bp]
    test ax,ax
    jns .fmt_uc
    neg ax
    mov bx,ax
    mov al,#0x2D
    stosb
    mov ax,bx
    jmp .fmt_uc
.fmt_u:
    mov ax,[bp]
.fmt_uc:
    inc bp
    inc bp
    call _tiny__put_udec_r
    jmp .fmt_next
.fmt_x:
    mov al,[bp]
    inc bp
    inc bp
    call _tiny__put_hex2_r
    jmp .fmt_next
.fmt_i:
    push si
    mov si,[bp]
    inc bp
    inc bp
    call .fmt_oct
    call .fmt_dotoct
    call .fmt_dotoct
    call .fmt_dotoct
    pop si
    jmp .fmt_next
.fmt_dotoct:
    mov al,#0x2E
    stosb
.fmt_oct:
    lodsb
    xor ah,ah
    br _tiny__put_udec_r
.fmt_done:
    stosb
    dec di
    mov ax,di
    pop bp
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    ret
#endasm
