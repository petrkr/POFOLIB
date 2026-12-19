/* hello: console output with the tiny module only - no libdos stdio.
   Demonstrates tiny_con_puts and tiny_fmt (%s %u %d %x %i).
   Modules: tiny. */
#include "tiny.h"

char line[64];
unsigned char addr[4] = { 192, 168, 1, 10 };

int main()
{
    tiny_con_puts("Hello, Portfolio!\r\n");
    tiny_fmt(line, "%s %u %d %x %i\r\n", "fmt:", 42, -7, 0xab, addr);
    tiny_con_puts(line);
    return 0;
}
