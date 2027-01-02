/* pofo_rom_int9_revector: prints "R9 <initial> <set0 ret> <query>
   <set1 ret> <query>"; the initial state is restored at the end. */
#include "t_util.h"
#include "pofo_rom.h"

int main()
{
    int a, b, c, d, e;

    a = pofo_rom_int9_revector(POFO_QUERY);
    b = pofo_rom_int9_revector(0);
    c = pofo_rom_int9_revector(POFO_QUERY);
    d = pofo_rom_int9_revector(1);
    e = pofo_rom_int9_revector(POFO_QUERY);
    pofo_rom_int9_revector(a);
    tiny_fmt(t_line, "R9 %d %d %d %d %d\r\n", a, b, c, d, e);
    tiny_con_puts(t_line);
    return 0;
}
