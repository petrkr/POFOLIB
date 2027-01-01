/* pofo_rom_version: full buffer, cut to 3 bytes, size 0 (buffer
   untouched). Prints "R <len> <string>", "C <len> <string>",
   "Z <len> <first byte>". pofo_rom_bios_version: "B <len> <string>
   <len> <string cut to 3 bytes>". */
#include "t_util.h"
#include "pofo_rom.h"

char v[16];
char c[3];
char z[1];

int main()
{
    int n;

    n = pofo_rom_version(v, sizeof(v));
    tiny_fmt(t_line, "R %d %s\r\n", n, v);
    tiny_con_puts(t_line);
    n = pofo_rom_version(c, sizeof(c));
    tiny_fmt(t_line, "C %d %s\r\n", n, c);
    tiny_con_puts(t_line);
    z[0] = 'x';
    n = pofo_rom_version(z, 0);
    tiny_fmt(t_line, "Z %d %x\r\n", n, z[0]);
    tiny_con_puts(t_line);
    n = pofo_rom_bios_version(v, sizeof(v));
    tiny_fmt(t_line, "B %d %s ", n, v);
    tiny_con_puts(t_line);
    n = pofo_rom_bios_version(c, sizeof(c));
    tiny_fmt(t_line, "%d %s\r\n", n, c);
    tiny_con_puts(t_line);
    return 0;
}
