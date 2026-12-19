/* tiny_only: the smallest useful program - only module tiny is built
   into the archive (4th pofo_lib argument), nothing from the ROM
   helpers. Compare the .COM size with the other examples.
   Modules: tiny. */
#include "tiny.h"

char line[32];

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
    char *end;

    cls();
    tiny_con_puts("tiny_only: module tiny only\r\n");
    end = tiny_fmt(line, "n=%u x=%x", 1234, 0x5a);
    tiny_str_copy(end, "\r\n");
    tiny_con_puts(line);
    return 0;
}
