/* box: clear the screen and draw a single and a double line box.
   Demonstrates pofo_clear_screen, pofo_draw_box_ex (style, page).
   Modules: screen, box (+tiny for the text). */
#include "pofo_screen.h"
#include "pofo_box.h"
#include "tiny.h"

static void wait_key()
{
#asm
    mov ah,#8
    int $21
#endasm
}

int main()
{
    pofo_clear_screen();
    tiny_con_puts("box: single and double box");
    pofo_draw_box_ex(POFO_COORD(1, 0), POFO_COORD(6, 17), POFO_BOX_SINGLE, 0);
    pofo_draw_box_ex(POFO_COORD(1, 20), POFO_COORD(6, 38), POFO_BOX_DOUBLE, 0);
    pofo_gotoxy(2, 3);
    tiny_con_puts("SINGLE");
    pofo_gotoxy(22, 3);
    tiny_con_puts("DOUBLE");
    pofo_gotoxy(0, 7);
    tiny_con_puts("press a key");
    wait_key();
    pofo_clear_screen();
    return 0;
}
