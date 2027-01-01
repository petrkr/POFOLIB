/* INT 61h serial/peripheral services. Prints "P <params>" and
   "I <peripheral id>" (-1 = none), "S <serial id> <parallel id>" as
   stored in the BIOS data area after setid(0, 0x5A) / setid(1, 0xA5)
   (restored at the end), and "E <port> <value>" (decimal port) of table entry 9 after
   preset(9, 0x0300, 0x5A) (restored at the end). */
#include "t_util.h"
#include "pofo_serial.h"

static int t_peek196()
{
#asm
    push ds
    mov ax,#0x40
    mov ds,ax
    mov al,[0x196]
    xor ah,ah
    pop ds
#endasm
}

static int t_peek197()
{
#asm
    push ds
    mov ax,#0x40
    mov ds,ax
    mov al,[0x197]
    xor ah,ah
    pop ds
#endasm
}

int main()
{
    unsigned char v0, v1, v2;
    int p0, s0, s1, p1, p2, s2, s3;

    tiny_fmt(t_line, "P %d\r\n", pofo_serial_params());
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "I %d\r\n", pofo_serial_id());
    tiny_con_puts(t_line);

    s0 = t_peek196();
    s1 = t_peek197();
    pofo_serial_setid(0, 0x5A);
    pofo_serial_setid(1, 0xA5);
    s2 = t_peek196();
    s3 = t_peek197();
    pofo_serial_setid(0, s0);
    pofo_serial_setid(1, s1);
    tiny_fmt(t_line, "S %x %x %d %d\r\n", s2, s3, t_peek196() == s0, t_peek197() == s1);
    tiny_con_puts(t_line);

    p0 = pofo_serial_entry(9, &v0);
    pofo_serial_preset(9, 0x0300, 0x5A);
    p1 = pofo_serial_entry(9, &v1);
    pofo_serial_preset(9, p0, v0);
    p2 = pofo_serial_entry(9, &v2);
    tiny_fmt(t_line, "E %u %x %d %d\r\n", p1, v1, p2 == p0, v2 == v0);
    tiny_con_puts(t_line);
    return 0;
}
