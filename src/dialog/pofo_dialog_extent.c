#include "pofo_dialog.h"

/* pofo_dialog_extent(top_left, text, title): bottom_right of the box the
   ROM draws at top_left (see pofo_dialog.h). The title sits in the top
   border, so the box is (text lines + 2) rows tall; the interior is as
   wide as the longest of the title and the text lines ('\n' separates
   lines), plus a space and a border on each side. A 0 title counts as
   empty.

   Hand-written for size: top_left is a packed row/column word, so
   "row + lines + 1" and "col + width + 3" are plain additions to it
   (0x0203 up front, 0x0100 per '\n', width at the end). Only AX, BX, CX
   and DX are used, so no register saving in either convention; the
   arguments are read from the stack (no static copies), with top_left
   already in AX under __FIRST_ARG_IN_AX__. The strings are DS data, scanned via BX. */
#asm
    .text
    export _pofo_dialog_extent
_pofo_dialog_extent:
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,2[bx]
    mov bx,4[bx]
#else
    mov ax,2[bx]
    mov dx,4[bx]
    mov bx,6[bx]
#endif
    add ax,#0x0203
    xor cx,cx
    test bx,bx
    jz .ext_text
.ext_title:
    cmpb [bx],#0
    je .ext_text
    inc bx
    inc cx
    jmp .ext_title
.ext_text:
    mov bx,dx
    xor dx,dx
.ext_loop:
    cmpb [bx],#0
    je .ext_done
    cmpb [bx],#10
    jne .ext_char
    xor dx,dx
    add ax,#0x0100
    jmp .ext_next
.ext_char:
    inc dx
    cmp dx,cx
    jbe .ext_next
    mov cx,dx
.ext_next:
    inc bx
    jmp .ext_loop
.ext_done:
    add ax,cx
    ret
#endasm
