/* pofo_menu_draw is draw-only (single-line box): it must
   return at once. "RETURNED" is printed right after the call, before the
   key wait, so it is only on screen if the call did not block. */
#include "t_util.h"
#include "pofo_menu.h"

unsigned char area[T_AREA_SIZE];
char mtext[] = "Menu\0One\0Two\0Three\0";

int main()
{
    pofo_screen_save(T_AREA_TL, T_AREA_BR, area);
    pofo_menu_draw(POFO_COORD(1, 2), mtext, 0, 0, 0, 0);
    pofo_screen_goto(POFO_COORD(6, 0));
    tiny_con_puts("RETURNED");
    t_getkey();
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);
    pofo_screen_goto(POFO_COORD(1, 0));
    tiny_con_puts("DONE\r\n");
    return 0;
}
