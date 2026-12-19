/* lowmem: same kind of program as the others, but started by our own
   start.c instead of libdos (-x link). Everything is compiled with
   -C-c -C-f, so no libc function that takes arguments may be called;
   tiny_* and pofo_* are fine. See README.md.
   Modules: screen, tiny. */
#include "pofo_screen.h"
#include "tiny.h"

char line[40];
unsigned int counter;           /* BSS: zeroed by start.c */

static void wait_key()
{
#asm
    mov ah,#8
    int $21
#endasm
}

int main()
{
    pofo_clear_screen();
    tiny_fmt(line, "counter=%u (BSS zero)\r\n", counter);
    tiny_con_puts(line);
    wait_key();
    return 0;
}
