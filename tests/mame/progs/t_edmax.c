/* Title + prompt at exactly 253 chars must reach the ROM editor.
   Two cases: A 3+250, B 253+0. Prints "A|B <ret> <value>". */
#include "t_util.h"
#include "pofo_edit.h"

/* The ROM may draw on any row, so save/restore the whole screen. */
#define FULL_BR POFO_COORD(7, 39)
unsigned char area[320];
unsigned int exit_keys[3] = { 0x000D, 0x001B, 0 };
char a[300], b[300], v[8];

static void fill(s, n)
char *s;
int n;
{
    int i;

    for (i = 0; i < n; i++)
        s[i] = 'p';
    s[n] = 0;
}

int main()
{
    int r, ra;

    pofo_screen_save(POFO_COORD(0, 0), FULL_BR, area);
    a[0] = 'L'; a[1] = 'i'; a[2] = 'm'; a[3] = 0;
    fill(b, 250);
    v[0] = 0;
    r = pofo_edit_line(POFO_COORD(2, 2), a, b, v, 7, 20,
                       POFO_EDIT_MODE_CLEAR_ON_ENTRY, POFO_BOX_SINGLE,
                       exit_keys);
    pofo_screen_restore(POFO_COORD(0, 0), FULL_BR, area);
    ra = r;

    fill(a, 253);
    b[0] = 0;
    pofo_screen_save(POFO_COORD(0, 0), FULL_BR, area);
    r = pofo_edit_line(POFO_COORD(2, 2), a, b, v, 7, 20,
                       POFO_EDIT_MODE_CLEAR_ON_ENTRY, POFO_BOX_SINGLE,
                       exit_keys);
    pofo_screen_restore(POFO_COORD(0, 0), FULL_BR, area);
    pofo_screen_goto(POFO_COORD(1, 0));
    tiny_fmt(t_line, "A %d %s\r\n", ra, v);
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "B %d %s\r\n", r, v);
    tiny_con_puts(t_line);
    return 0;
}
