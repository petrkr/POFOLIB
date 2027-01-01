/* Cursor mode get, virtual screen position get/set/move (in Static PC
   mode, with clamping) and the system status line. The status line is
   shown at row 7 ("SLTEST" in row 0), removed ("SLOFF" in row 1), each
   time waiting for a key; afterwards it prints
   (back in 40x8, positions as row*100+col):
   "C <cur> <set> <now>", "V <9 positions>" (initial get, set returns the
   old one, get, right 4, down 2, left 20, up 1, down 50, right 100). */
#include "t_util.h"

int c0, c1, c2;
unsigned int v[9];

static unsigned int rc(p)
unsigned int p;
{
    return POFO_COORD_ROW(p) * 100 + POFO_COORD_COL(p);
}

int main()
{
    int m, i;

    c0 = pofo_screen_cursor(POFO_SCREEN_GET);
    c1 = pofo_screen_cursor(POFO_CURSOR_UNDERLINE);
    c2 = pofo_screen_cursor(POFO_SCREEN_GET);
    pofo_screen_cursor(c0);

    m = pofo_screen_mode(POFO_SCREEN_80X25);
    v[0] = pofo_screen_vpos(POFO_SCREEN_GET);
    v[1] = pofo_screen_vpos(POFO_COORD(3, 5));
    v[2] = pofo_screen_vpos(POFO_SCREEN_GET);
    pofo_screen_vmove(POFO_SCREEN_RIGHT, 4);
    v[3] = pofo_screen_vpos(POFO_SCREEN_GET);
    pofo_screen_vmove(POFO_SCREEN_DOWN, 2);
    v[4] = pofo_screen_vpos(POFO_SCREEN_GET);
    pofo_screen_vmove(POFO_SCREEN_LEFT, 20);
    v[5] = pofo_screen_vpos(POFO_SCREEN_GET);
    pofo_screen_vmove(POFO_SCREEN_UP, 1);
    v[6] = pofo_screen_vpos(POFO_SCREEN_GET);
    pofo_screen_vmove(POFO_SCREEN_DOWN, 50);
    v[7] = pofo_screen_vpos(POFO_SCREEN_GET);
    pofo_screen_vmove(POFO_SCREEN_RIGHT, 100);
    v[8] = pofo_screen_vpos(POFO_SCREEN_GET);
    pofo_screen_vpos(POFO_COORD(0, 0));
    pofo_refresh_screen();
    pofo_screen_mode(m);

    pofo_clear_screen();
    pofo_gotoxy(0, 0);
    tiny_con_puts("SLTEST");
    pofo_screen_status_line(1, POFO_COORD(7, 0));
    t_getkey();
    pofo_screen_status_line(0, POFO_COORD(7, 0));
    pofo_gotoxy(0, 1);
    tiny_con_puts("SLOFF");
    t_getkey();

    pofo_clear_screen();
    tiny_fmt(t_line, "C %d %d %d\r\n", c0, c1, c2);
    tiny_con_puts(t_line);
    tiny_con_puts("V");
    for (i = 0; i < 9; i++) {
        tiny_fmt(t_line, " %u", rc(v[i]));
        tiny_con_puts(t_line);
    }
    tiny_con_puts("\r\n");
    return 0;
}
