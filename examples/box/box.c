/* box: clear the screen and draw a single and a double line box.
   Demonstrates pofo_screen_clear, pofo_box_draw_ex (style, page).
   Modules: screen, box, tiny. */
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
    pofo_screen_clear();
    tiny_con_puts("box: single and double box");
    pofo_box_draw_ex(POFO_COORD(1, 0), POFO_COORD(6, 17), POFO_BOX_SINGLE, 0);
    pofo_box_draw_ex(POFO_COORD(1, 20), POFO_COORD(6, 38), POFO_BOX_DOUBLE, 0);
    pofo_screen_goto(POFO_COORD(3, 2));
    tiny_con_puts("SINGLE");
    pofo_screen_goto(POFO_COORD(3, 22));
    tiny_con_puts("DOUBLE");
    pofo_screen_goto(POFO_COORD(7, 0));
    tiny_con_puts("press a key");
    wait_key();
    pofo_screen_clear();
    return 0;
}
