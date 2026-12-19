/* tiny_only: the smallest useful program - only module tiny is built
   into the archive (4th pofo_lib argument), nothing from the ROM
   helpers. Compare the .COM size with the other examples.
   Modules: tiny. */
#include "tiny.h"

char line[32];

int main()
{
    char *end;

    end = tiny_fmt(line, "n=%u x=%x", 1234, 0x5a);
    tiny_str_copy(end, "\r\n");
    tiny_con_puts(line);
    return 0;
}
