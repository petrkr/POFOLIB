/* Message dialog (title+text), error dialog (no title), two-line text,
   and the POFO_DIALOG_TEXT_MAX (96) boundary: strlen(title)+strlen(text)
   <= 93 is drawn, one more returns POFO_NO_MEMORY (nothing drawn).
   Each is shown at (1,2); screen rows 1..6 are saved/restored around it.
   Prints the pofo_dialog_extent() of each as "En row col". */
#include "t_util.h"
#include "pofo_dialog.h"

unsigned char area[T_AREA_SIZE];
unsigned int e1, e2, e3, e4;
int r5, r6, r7, r8, r9;
/* 3 lines of 30, 30, 31 chars: 93 chars incl. the two newlines */
#define S10 "0123456789"
#define T93 S10 S10 S10 "\n" S10 S10 S10 "\n" S10 S10 S10 "0"
#define T94 T93 "x"
#define TL 0x0102      /* POFO_COORD(1, 2); kept literal: the expanded call line would exceed the bcc preprocessor line limit */
#define TL3 POFO_COORD(1, 14)   /* elsewhere: shows whether the error dialog erased itself */

int main()
{
    pofo_screen_save(T_AREA_TL, T_AREA_BR, area);
    pofo_dialog_message(TL, "Hello", "Title");
    e1 = pofo_dialog_extent(TL, "Hello", "Title");
    t_getkey();
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);

    pofo_dialog_error(TL, "Oops");              /* blocks, self-erasing */
    e2 = pofo_dialog_extent(TL, "Oops", 0);

    pofo_dialog_message(TL3, "A\nB", "Ttl3");
    e3 = pofo_dialog_extent(TL3, "A\nB", "Ttl3");
    t_getkey();
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);

    pofo_dialog_message(TL, "L1\nLONGER LINE 2\nL3", "T4");   /* 3 lines */
    e4 = pofo_dialog_extent(TL, "L1\nLONGER LINE 2\nL3", "T4");
    t_getkey();
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);

    r5 = pofo_dialog_message(TL, T93, "");      /* exactly at the limit */
    t_getkey();
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);

    r6 = pofo_dialog_message(TL, T94, "");      /* one over */
    r7 = pofo_dialog_message(TL, T93, "T");     /* title makes it one over */
    r8 = pofo_dialog_error(TL, T94);            /* one over: returns at once */
    pofo_screen_goto(POFO_COORD(7, 0));
    tiny_con_puts("FAILS");
    t_getkey();
    pofo_screen_goto(POFO_COORD(7, 0));
    tiny_con_puts("     ");

    r9 = pofo_dialog_error(TL, T93);            /* at the limit, 3 lines */
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);

    pofo_screen_goto(POFO_COORD(1, 0));
    tiny_fmt(t_line, "E1 %u %u\r\n", POFO_COORD_ROW(e1), POFO_COORD_COL(e1));
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "E2 %u %u\r\n", POFO_COORD_ROW(e2), POFO_COORD_COL(e2));
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "E3 %u %u\r\n", POFO_COORD_ROW(e3), POFO_COORD_COL(e3));
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "E4 %u %u\r\n", POFO_COORD_ROW(e4), POFO_COORD_COL(e4));
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "R %d %d %d %d %d\r\n", r5, r6, r7, r8, r9);
    tiny_con_puts(t_line);
    return 0;
}
