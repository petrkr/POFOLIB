/* cursor: cycle the hardware cursor through off/underline/block and
   restore the previous mode at exit.
   Demonstrates pofo_set_cursor_mode (returns the old mode) and
   pofo_gotoxy (column, row). Modules: screen. */
#include "pofo_screen.h"

static void wait_key()
{
#asm
    mov ah,#8
    int $21
#endasm
}

int main()
{
    int old;
    int mode;

    pofo_clear_screen();
    old = pofo_set_cursor_mode(POFO_CURSOR_UNDERLINE);
    for (mode = POFO_CURSOR_OFF; mode <= POFO_CURSOR_BLOCK; mode++) {
        pofo_set_cursor_mode(mode);
        pofo_gotoxy(5 + mode * 10, 3);
        wait_key();
    }
    if (old != POFO_INVALID_CURSOR_MODE)
        pofo_set_cursor_mode(old);
    return 0;
}
