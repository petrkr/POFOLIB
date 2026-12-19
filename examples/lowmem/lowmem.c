/* lowmem: no libdos crt0 - started by our own start.c (-x link).
   Everything is compiled with -C-c -C-f, so no libc function that takes
   arguments may be called; tiny_* and pofo_* are fine. See README.md.
   Shows: BSS zeroed by start.c, tiny_fmt, and the SP/DS/CS it got.
   Modules: screen, tiny. */
#include "pofo_screen.h"
#include "tiny.h"

#define HI(v) ((v) >> 8)
#define LO(v) ((v) & 255)

char line[48];
unsigned int counter;           /* BSS: zeroed by start.c */
unsigned int regs[3];           /* SP, DS, CS */
unsigned char addr[4] = { 10, 0, 0, 1 };

int main()
{
#asm
    mov bx,#_regs
    mov [bx],sp
    mov [bx+2],ds
    mov [bx+4],cs
#endasm
    pofo_clear_screen();
    tiny_con_puts("lowmem: no libdos crt0\r\n");
    tiny_con_puts(counter == 0 ? "BSS zeroed: OK\r\n" : "BSS zeroed: FAIL\r\n");
    tiny_fmt(line, "fmt: %u %d %x %i\r\n", 42, -7, 0xab, addr);
    tiny_con_puts(line);
    tiny_fmt(line, "SP=%x%x DS=%x%x CS=%x%x\r\n", HI(regs[0]), LO(regs[0]),
             HI(regs[1]), LO(regs[1]), HI(regs[2]), LO(regs[2]));
    tiny_con_puts(line);
    tiny_con_puts("press a key to exit");
#asm
    mov ah,#8
    int $21
#endasm
    return 0;
}
