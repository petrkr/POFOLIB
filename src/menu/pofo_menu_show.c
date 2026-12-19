#include "pofo_menu.h"

static unsigned int pofo_menu_top_left;
static char *pofo_menu_text;
static char *pofo_menu_defaults;
static unsigned int pofo_menu_show_ax;
static unsigned int pofo_menu_show_cx;
static unsigned char pofo_menu_type_depth;

int pofo_menu_show(top_left, text, defaults, top_line, selected, type_depth)
unsigned int top_left;
char *text;
char *defaults;
unsigned char top_line;
unsigned char selected;
unsigned char type_depth;
{
    pofo_menu_top_left = top_left;
    pofo_menu_text = text;
    pofo_menu_defaults = defaults;
    pofo_menu_show_cx = ((unsigned int)top_line << 8) | selected;
    pofo_menu_type_depth = type_depth;

#asm
#if !__CALLER_SAVES__
    push si
    push di
#endif
    push es
    mov al,_pofo_menu_type_depth
    mov ah,#0x0F
    xor bx,bx
    mov cx,_pofo_menu_show_cx
    mov dx,_pofo_menu_top_left
    mov si,_pofo_menu_text
    mov di,_pofo_menu_defaults
    or di,di
    jnz .show_have_defaults
    mov di,#0xFFFF
.show_have_defaults:
    mov es,di
    int 0x60
    mov _pofo_menu_show_ax,ax
    pop es
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
#endasm

    return (int)pofo_menu_show_ax;
}
