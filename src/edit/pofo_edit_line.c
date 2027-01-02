#include "pofo_edit.h"

/*
 * pofo_edit_line(top_left, title, prompt, value, max, width, mode,
 *                window, exit_keys): see pofo_edit.h.
 *
 * Hand-written for size. No static data: a stack frame holds
 * title\0prompt\0\0 (title + prompt + 3 <= POFO_EDIT_TP_SIZE, else
 * POFO_EDIT_TEXT_TOO_LONG) followed by the INT 60h/AH=01h descriptor,
 * for the duration of the call (the ROM reads both via DS, so SS == DS).
 * The descriptor is written by one stos chain: the ROM fields are
 * contiguous and in order, so it needs no offsets. top_left goes in as one word, col (low byte) at x,
 * row (high byte) at y. The arguments are read from the stack via BX (no
 * static copies), top_left already in AX under __FIRST_ARG_IN_AX__; the
 * ROM's AX is returned as is.
 *
 * Descriptor layout (byte offsets, words unaligned):
 *    0 target offset     2 target segment    4 position     6 max length
 *    8 x                 9 y                10 mode        11 hit key
 *   13 title offset     15 title segment    17 exit keys offset
 *   19 exit keys segment 21 getkey offset   23 getkey segment
 *   25 width            26 window box       27 reserved    29 reserved
 *   31 undelete offset  33 undelete segment
 */

#define POFO_EDIT_TP_SIZE    256
#define POFO_EDIT_BLOCK_SIZE 35
#define POFO_EDIT_FRAME      (POFO_EDIT_TP_SIZE + POFO_EDIT_BLOCK_SIZE)

#if __FIRST_ARG_IN_AX__
#define LE_TITLE  2
#define LE_PROMPT 4
#define LE_VALUE  6
#define LE_MAX    8
#define LE_WIDTH  10
#define LE_MODE   12
#define LE_WINDOW 14
#define LE_EXIT   16
#else
#define LE_TOP    2
#define LE_TITLE  4
#define LE_PROMPT 6
#define LE_VALUE  8
#define LE_MAX    10
#define LE_WIDTH  12
#define LE_MODE   14
#define LE_WINDOW 16
#define LE_EXIT   18
#endif

#asm
    .text
    export _pofo_edit_line
_pofo_edit_line:
    mov bx,sp
#if !__CALLER_SAVES__
    push si
    push di
#endif
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov dx,LE_TOP[bx]
#endif
    sub sp,#POFO_EDIT_FRAME
    push ds
    pop es
    cld
    mov di,sp
    mov cx,#POFO_EDIT_TP_SIZE-2
    mov si,LE_TITLE[bx]
    call .le_copy
    mov si,LE_PROMPT[bx]
    call .le_copy
    stosb

    mov di,sp
    add di,#POFO_EDIT_TP_SIZE
    mov ax,LE_VALUE[bx]
    stosw
    mov ax,ds
    stosw
    xor ax,ax
    stosw
    mov ax,LE_MAX[bx]
    stosw
    mov ax,dx
    stosw
    mov al,LE_MODE[bx]
    stosb
    xor ax,ax
    stosw
    mov ax,sp
    stosw
    mov ax,ds
    stosw
    mov ax,LE_EXIT[bx]
    stosw
    mov ax,ds
    stosw
    mov ax,#_pofo_edit_getkey
    stosw
    mov ax,cs
    stosw
    mov al,LE_WIDTH[bx]
    stosb
    mov al,LE_WINDOW[bx]
    stosb
    xor ax,ax
    stosw
    stosw
    mov ax,#_pofo_edit_undelete
    stosw
    mov ax,cs
    stosw

    lea si,-POFO_EDIT_BLOCK_SIZE[di]
    mov ax,#0x0100
    int 0x60
.le_ret:
    add sp,#POFO_EDIT_FRAME
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    ret

! Copy the DS:SI string with its \0 to ES:DI; CX = characters still
! allowed. Over the limit it drops its own return address and returns
! POFO_EDIT_TEXT_TOO_LONG from pofo_edit_line.
.le_copy:
    lodsb
    stosb
    test al,al
    jz .le_cret
    loop .le_copy
    pop ax
    mov ax,#POFO_EDIT_TEXT_TOO_LONG
    jmp .le_ret
.le_cret:
    ret

! Far callbacks from the ROM editor. getkey returns AX = ASCII (AH 0) or
! scan code (AH 1); undelete does nothing. The ROM editor needs SI and DS
! kept across getkey; INT 16h/AH=0 keeps them, so nothing is saved here.
_pofo_edit_getkey:
    xor ah,ah
    int 0x16
    test al,al
    jz .gk_scan
    xor ah,ah
_pofo_edit_undelete:
    retf
.gk_scan:
    mov al,ah
    mov ah,#1
    retf
#endasm
