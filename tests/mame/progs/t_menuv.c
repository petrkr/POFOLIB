/* Menu with values text (a value shown right of each item); prints
   the selection ("SEL top item") or "ESC", and the AH=10h bottom-right.
   Text and values use the POFO_MENU_* macros (built with -ansi). */
#include "t_util.h"
#include "pofo_menu.h"

unsigned char area[T_AREA_SIZE];
char mtext[] = POFO_MENU_TITLE("Menu")
    POFO_MENU_ITEM("One")
    POFO_MENU_ITEM("Two")
    POFO_MENU_ITEM("Three");
char vtext[] = POFO_MENU_VALUE("Yes")
    POFO_MENU_VALUE("No")
    POFO_MENU_VALUE("Maybe");
unsigned int br;
int r;

int main()
{
    pofo_screen_save(T_AREA_TL, T_AREA_BR, area);
    pofo_menu_size(POFO_COORD(1, 2), mtext, vtext, &br);
    r = pofo_menu_show(POFO_COORD(1, 2), mtext, vtext, 0, 0, 0);
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);
    pofo_screen_goto(POFO_COORD(1, 0));
    if (r == -1)
        tiny_con_puts("ESC\r\n");
    else {
        tiny_fmt(t_line, "SEL %u %u\r\n", POFO_HIGH_BYTE(r), POFO_LOW_BYTE(r));
        tiny_con_puts(t_line);
    }
    tiny_fmt(t_line, "BR %u %u\r\n", POFO_COORD_ROW(br), POFO_COORD_COL(br));
    tiny_con_puts(t_line);
    return 0;
}
