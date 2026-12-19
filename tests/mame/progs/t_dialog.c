/* Message dialog (title+text), error dialog (no title), two-line text.
   Each is shown at (1,2); screen rows 1..6 are saved/restored around it.
   Prints the pofo_dialog_extent() of each as "En row col". */
#include "t_util.h"
#include "pofo_dialog.h"

unsigned char area[T_AREA_SIZE];
unsigned int e1, e2, e3, e4;
#define TL POFO_COORD(1, 2)
#define TL3 POFO_COORD(1, 14)   /* elsewhere: shows whether the error dialog erased itself */

int main()
{
    pofo_screen_save(T_AREA_TL, T_AREA_BR, area);
    pofo_message_dialog(TL, "Hello", "Title");
    e1 = pofo_dialog_extent(TL, "Hello", "Title");
    t_getkey();
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);

    pofo_error_dialog(TL, "Oops");              /* blocks, self-erasing */
    e2 = pofo_dialog_extent(TL, "Oops", 0);

    pofo_message_dialog(TL3, "A\nB", "Ttl3");
    e3 = pofo_dialog_extent(TL3, "A\nB", "Ttl3");
    t_getkey();
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);

    pofo_message_dialog(TL, "L1\nLONGER LINE 2\nL3", "T4");   /* 3 lines */
    e4 = pofo_dialog_extent(TL, "L1\nLONGER LINE 2\nL3", "T4");
    t_getkey();
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);

    pofo_gotoxy(0, 1);
    tiny_fmt(t_line, "E1 %u %u\r\n", POFO_COORD_ROW(e1), POFO_COORD_COL(e1));
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "E2 %u %u\r\n", POFO_COORD_ROW(e2), POFO_COORD_COL(e2));
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "E3 %u %u\r\n", POFO_COORD_ROW(e3), POFO_COORD_COL(e3));
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "E4 %u %u\r\n", POFO_COORD_ROW(e4), POFO_COORD_COL(e4));
    tiny_con_puts(t_line);
    return 0;
}
