#include "pofo_screen.h"

void pofo_clear_screen()
{
#asm
    mov ah,#$06
    xor al,al
    mov bh,#$07
    xor cx,cx
    mov dx,#$0727
    int $10
    mov ah,#$02             ! cursor home (page 0, row 0, col 0)
    xor bx,bx
    xor dx,dx
    int $10
#endasm
}
