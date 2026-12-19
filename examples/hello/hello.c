/* hello: console output with the tiny module only - no libdos stdio.
   Demonstrates tiny_con_puts and tiny_fmt (%s %u %d %x %i).
   Modules: tiny. */
#include "tiny.h"

char line[64];
unsigned char addr[4] = { 192, 168, 1, 10 };

/* Clear the screen and home the cursor (INT 10h) - no screen module. */
static void cls()
{
#asm
    mov ax,#$0600
    mov bh,#7
    xor cx,cx
    mov dx,#$0727
    int $10
    mov ah,#2
    xor bx,bx
    xor dx,dx
    int $10
#endasm
}

int main()
{
    cls();
    tiny_con_puts("hello: tiny_con_puts, tiny_fmt\r\n");
    tiny_con_puts("Hello, Portfolio!\r\n");
    tiny_fmt(line, "%s %u %d %x %i\r\n", "fmt:", 42, -7, 0xab, addr);
    tiny_con_puts(line);
    return 0;
}
