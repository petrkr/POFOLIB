#include "pofo_screen.h"

/* INT 10h/AH=02h set cursor position: x = column, y = row, page 0 (BH). */
void pofo_gotoxy(x, y)
int x;
int y;
{
#asm
#if __FIRST_ARG_IN_AX__
    mov bx,sp
    mov dl,al
    mov dh,2[bx]
#else
    mov bx,sp
    mov dh,4[bx]
    mov dl,2[bx]
#endif
    mov ah,#$02
    mov bx,#7
    int $10
#endasm
}
