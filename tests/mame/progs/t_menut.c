/* Menus whose title (17 chars, ending in the case letter so each menu
   is told apart on screen) is longer than the items, each shown and closed
   with ESC: A items + values, B items only, C single item "A", D item
   "A" with value "B". Prints the pofo_menu_size bottom-right of each:
   "<case> <row> <col>". */
#include "t_util.h"
#include "pofo_menu.h"

unsigned char area[T_AREA_SIZE];
char ta[] = "Network setting A\0Enabled\0SSID\0";
char tb[] = "Network setting B\0Enabled\0SSID\0";
char tc[] = "Network setting C\0A\0";
char td[] = "Network setting D\0A\0";
char vtext[] = "Yes\0abcde\0";
char btext[] = "B\0";
unsigned int br[4];
static char *texts[4] = { ta, tb, tc, td };
static char *values[4] = { vtext, 0, 0, btext };
static char *tag[4] = { "A", "B", "C", "D" };

int main()
{
    int i;

    pofo_screen_save(T_AREA_TL, T_AREA_BR, area);
    for (i = 0; i < 4; i++) {
        pofo_menu_size(POFO_COORD(1, 2), texts[i], values[i], &br[i]);
        pofo_menu_show(POFO_COORD(1, 2), texts[i], values[i], 0, 0, 0);
        pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);
    }
    pofo_screen_goto(POFO_COORD(1, 0));
    for (i = 0; i < 4; i++) {
        tiny_fmt(t_line, "%s %u %u\r\n", tag[i], POFO_COORD_ROW(br[i]),
                 POFO_COORD_COL(br[i]));
        tiny_con_puts(t_line);
    }
    return 0;
}
