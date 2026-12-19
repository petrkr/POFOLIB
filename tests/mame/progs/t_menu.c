/* 3-item menu at (1,2); prints the selection ("SEL top item") or "ESC". */
#include "t_util.h"
#include "pofo_menu.h"

unsigned char area[T_AREA_SIZE];
char mtext[] = "Menu\0One\0Two\0Three\0";
unsigned int br;
int r;

int main()
{
    pofo_screen_save(T_AREA_TL, T_AREA_BR, area);
    pofo_menu_getsize(POFO_COORD(1, 2), mtext, 0, &br);
    r = pofo_menu_show(POFO_COORD(1, 2), mtext, 0, 0, 0, POFO_BOX_DOUBLE);
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);
    pofo_gotoxy(0, 1);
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
