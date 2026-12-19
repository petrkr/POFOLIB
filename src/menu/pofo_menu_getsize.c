#include "pofo_menu.h"

static unsigned int pofo_menu_top_left;
static unsigned int pofo_menu_bottom_right;
static char *pofo_menu_text;
static char *pofo_menu_defaults;
static unsigned int pofo_menu_bytes;

unsigned int pofo_menu_getsize(top_left, text, defaults, bottom_right_out)
unsigned int top_left;
char *text;
char *defaults;
unsigned int *bottom_right_out;
{
    pofo_menu_top_left = top_left;
    pofo_menu_text = text;
    pofo_menu_defaults = defaults;

#asm
#if !__CALLER_SAVES__
    push si
    push di
#endif
    push es
    mov ax,#0x1000
    xor bx,bx
    mov dx,_pofo_menu_top_left
    mov si,_pofo_menu_text
    mov di,_pofo_menu_defaults
    or di,di
    jnz .getsize_have_defaults
    mov di,#0xFFFF
.getsize_have_defaults:
    mov es,di
    int 0x60
    mov _pofo_menu_bytes,bx
    mov _pofo_menu_bottom_right,cx
    pop es
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
#endasm

    *bottom_right_out = pofo_menu_bottom_right;
    return pofo_menu_bytes;
}
