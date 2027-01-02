#include "dialog_int.h"

/*
 * pofo__dialog_show: shared core of pofo_dialog_message and
 * pofo_dialog_error (internal, register entry, not callable from C).
 *
 *   AX = INT 60h action (0x1200 message / 0x1400 error), AL must be 0
 *   DX = top_left
 *   BX = title, or 0 for none
 *   CX = text
 *
 * Builds the ROM's segment list in a stack frame held for the duration
 * of the call (the ROM reads it via DS, so SS == DS) - title\0 only when a
 * title is given (AH=12h always needs one, even empty; AH=14h has no
 * title concept), then the text with '\n' turned into the \0 line
 * separator ('\n' itself isn't a line break to the ROM), then the final
 * \0 - and runs the INT 60h call. Returns AX = 0, or POFO_NO_MEMORY if
 * strlen(title) + strlen(text) + 3 > POFO_DIALOG_TEXT_MAX.
 * Action stays in AH and top_left in DX throughout; BX counts the
 * characters still allowed.
 */

#asm
    .text
    export _pofo__dialog_show
_pofo__dialog_show:
#if !__CALLER_SAVES__
    push si
    push di
#endif
    sub sp,#POFO_DIALOG_TEXT_MAX
    push ds
    pop es
    cld
    mov di,sp
    mov si,bx
    mov bx,#POFO_DIALOG_TEXT_MAX-3
    test si,si
    jz .dlg_text
.dlg_title:
    lodsb
    stosb
    test al,al
    jz .dlg_text
    dec bx
    jns .dlg_title
    jmp .dlg_full
.dlg_text:
    mov si,cx
.dlg_line:
    lodsb
    test al,al
    jz .dlg_end
    cmp al,#10
    jne .dlg_put
    xor al,al
.dlg_put:
    stosb
    dec bx
    jns .dlg_line
.dlg_full:
    mov ax,#-1
    jmp .dlg_out
.dlg_end:
    stosb
    stosb
    xor bx,bx
    mov cx,#1
    mov si,sp
    int 0x60
    xor ax,ax
.dlg_out:
    add sp,#POFO_DIALOG_TEXT_MAX
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    ret
#endasm
