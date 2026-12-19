/* cursor: step the hardware cursor through off/underline/block, one
   labelled line per mode, and restore the original mode at exit.
   Demonstrates pofo_set_cursor_mode (returns the old mode) and
   pofo_gotoxy (column, row). Modules: screen, tiny. */
#include "pofo_screen.h"
#include "tiny.h"

static char *names[3] = { "OFF", "UNDERLINE", "BLOCK" };
static char buf[44];

static void wait_key()
{
#asm
    mov ah,#8
    int $21
#endasm
}

/* Prints buf at column 0 of row. */
static void put(row)
int row;
{
    pofo_gotoxy(0, row);
    tiny_con_puts(buf);
}

int main()
{
    int old;
    int prev;
    int mode;

    pofo_clear_screen();
    tiny_str_copy(buf, "cursor: pofo_set_cursor_mode");
    put(0);
    old = pofo_set_cursor_mode(POFO_CURSOR_UNDERLINE);
    tiny_fmt(buf, "Original mode = %d", old);
    put(1);
    for (mode = POFO_CURSOR_OFF; mode <= POFO_CURSOR_BLOCK; mode++) {
        prev = pofo_set_cursor_mode(mode);
        tiny_fmt(buf, "Mode %s (prev %d) press a key", names[mode], prev);
        put(2 + mode);
        pofo_gotoxy(tiny_str_len(buf) + 1, 2 + mode);   /* cursor after label */
        wait_key();
    }
    if (old != POFO_INVALID_CURSOR_MODE)
        prev = pofo_set_cursor_mode(old);
    tiny_fmt(buf, "old mode restored (prev %d)", prev);
    put(5);
    return 0;
}
