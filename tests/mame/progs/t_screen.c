/* pofo_screen_clear / screen_goto / set_cursor_mode / screen_save+restore. */
#include "t_util.h"

unsigned char b1[24], b2[24];
int c0, c1, c2, c3, i, same;

int main()
{
    pofo_screen_clear();
    pofo_screen_goto(POFO_COORD(0, 0));  tiny_con_puts("A");
    pofo_screen_goto(POFO_COORD(0, 39)); tiny_con_puts("Z");
    pofo_screen_goto(POFO_COORD(1, 10)); tiny_con_puts("MID");
    pofo_screen_goto(POFO_COORD(2, 5));  tiny_con_puts("abcdefgh");
    pofo_screen_goto(POFO_COORD(3, 5));  tiny_con_puts("ijklmnop");

    /* save -> overwrite -> restore -> save again, compare in-program */
    pofo_screen_save(POFO_COORD(2, 5), POFO_COORD(3, 12), b1);
    pofo_screen_goto(POFO_COORD(2, 5));  tiny_con_puts("XXXXXXXX");
    pofo_screen_goto(POFO_COORD(3, 5));  tiny_con_puts("YYYYYYYY");
    pofo_screen_restore(POFO_COORD(2, 5), POFO_COORD(3, 12), b1);
    pofo_screen_save(POFO_COORD(2, 5), POFO_COORD(3, 12), b2);
    same = 1;
    for (i = 0; i < 16; i++)
        if (b1[i] != b2[i]) same = 0;
    pofo_screen_goto(POFO_COORD(4, 0));

    c0 = pofo_screen_cursor(POFO_CURSOR_UNDERLINE);   /* = initial mode */
    c1 = pofo_screen_cursor(POFO_CURSOR_BLOCK);       /* = 1 */
    c2 = pofo_screen_cursor(POFO_CURSOR_OFF);         /* = 2 */
    c3 = pofo_screen_cursor(7);                       /* invalid = -1 */
    pofo_screen_cursor(c0);
    tiny_fmt(t_line, "%s CUR %d %d %d %d\r\n", same ? "SAVE_OK" : "SAVE_BAD",
             c0, c1, c2, c3);
    pofo_screen_goto(POFO_COORD(4, 0));
    tiny_con_puts(t_line);
    return 0;
}
