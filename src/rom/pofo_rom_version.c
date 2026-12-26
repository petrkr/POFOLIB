#include "pofo_rom.h"

/*
 * pofo_rom_version(buf, size): see pofo_rom.h.
 *
 * INT 60h/00h returns DS:DX = the version string in the ROM; it changes
 * only DS and DX. The string is copied from there (DS:SI) to the
 * caller's buffer (ES:DI = the caller's DS) while DX counts its full
 * length; characters are stored only while DX < size, which leaves room
 * for the terminator. The arguments are read from the stack via BX (no
 * static copies), buf already in AX under __FIRST_ARG_IN_AX__.
 */
#asm
    .text
    export _pofo_rom_version
_pofo_rom_version:
    mov bx,sp
#if !__CALLER_SAVES__
    push si
    push di
#endif
#if __FIRST_ARG_IN_AX__
    mov di,ax
    mov cx,2[bx]
#else
    mov di,2[bx]
    mov cx,4[bx]
#endif
    push ds
    pop es
    push ds
    xor ax,ax
    int 0x60
    mov si,dx
    xor dx,dx
    cld
.rv_loop:
    lodsb
    test al,al
    jz .rv_end
    inc dx
    cmp dx,cx
    jae .rv_loop
    stosb
    jmp .rv_loop
.rv_end:
    jcxz .rv_ret
    stosb
.rv_ret:
    pop ds
    mov ax,dx
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    ret
#endasm
