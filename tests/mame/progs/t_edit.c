/* Two line edits: max 15 (IPv4 text) and max 4 (overflow test).
   Prints "V1 <value> K <exit key>" and "V2 ...". */
#include "t_util.h"
#include "pofo_edit.h"

unsigned char area[T_AREA_SIZE];
unsigned int exit_keys[3] = { 0x000D, 0x001B, 0 };
char v1[16], v2[5];
int k1, k2;

int main()
{
    pofo_screen_save(T_AREA_TL, T_AREA_BR, area);
    v1[0] = 0;
    k1 = pofo_edit_line(POFO_COORD(2, 2), "First", "IP:", v1, 15, 30,
                        POFO_EDIT_MODE_CLEAR_ON_ENTRY, POFO_BOX_DOUBLE,
                        exit_keys);
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);
    v2[0] = 0;
    k2 = pofo_edit_line(POFO_COORD(2, 2), "Second", "N:", v2, 4, 30,
                        POFO_EDIT_MODE_CLEAR_ON_ENTRY, POFO_BOX_SINGLE,
                        exit_keys);
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);
    pofo_screen_goto(POFO_COORD(1, 0));
    tiny_fmt(t_line, "V1 %s K %u\r\n", v1, k1);
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "V2 %s K %u\r\n", v2, k2);
    tiny_con_puts(t_line);
    return 0;
}
