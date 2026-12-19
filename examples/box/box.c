/* box: clear the screen and draw a single and a double line box.
   Demonstrates pofo_clear_screen, pofo_draw_box_ex (style, page).
   Modules: screen, box. */
#include "pofo_screen.h"
#include "pofo_box.h"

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
    pofo_draw_box_ex(POFO_COORD(0, 0), POFO_COORD(5, 17), POFO_BOX_SINGLE, 0);
    pofo_draw_box_ex(POFO_COORD(1, 20), POFO_COORD(7, 38), POFO_BOX_DOUBLE, 0);
    wait_key();
    pofo_clear_screen();
    return 0;
}
