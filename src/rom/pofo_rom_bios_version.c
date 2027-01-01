#include "pofo_rom.h"

/*
 * pofo_rom_bios_version(buf, size): see pofo_rom.h.
 *
 * INT 61h/2Ch returns BX = offset of the '$'-terminated version string
 * and sets DS (the caller's, clobbered) to 0040h, which is wrong: the
 * string is in the ROM segment E000h. Copied as pofo_rom_version does,
 * from E000:BX up to the '$'; DS is restored from the stack.
 */
#asm
    .text
    export _pofo_rom_bios_version
_pofo_rom_bios_version:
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
    mov ah,#0x2C
    int 0x61
    mov si,bx
    mov ax,#0xE000
    mov ds,ax
    xor dx,dx
    cld
.bv_loop:
    lodsb
    cmp al,#0x24
    je .bv_end
    inc dx
    cmp dx,cx
    jae .bv_loop
    stosb
    jmp .bv_loop
.bv_end:
    jcxz .bv_ret
    xor al,al
    stosb
.bv_ret:
    pop ds
    mov ax,dx
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    ret
#endasm
