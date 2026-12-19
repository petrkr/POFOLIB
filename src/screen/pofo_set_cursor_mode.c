#include "pofo_screen.h"

static unsigned char pofo_cursor_mode_value;
static unsigned char pofo_cursor_mode_old;

int pofo_set_cursor_mode(mode)
enum pofo_cursor_mode mode;
{
    if ((unsigned int)mode > POFO_CURSOR_BLOCK)
        return POFO_INVALID_CURSOR_MODE;

    pofo_cursor_mode_value = (unsigned char)mode;
#asm
    mov ah,#$0F
    mov al,#1
    xor bx,bx
    mov bl,_pofo_cursor_mode_value
    int $61
    mov _pofo_cursor_mode_old,bl
#endasm
    return (int)pofo_cursor_mode_old;
}
