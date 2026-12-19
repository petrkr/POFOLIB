/* tiny_fmt sanity: one result per line, fits 40x8 (<= 4 rows below BEGIN). */
#include "tiny.h"

char buf[48];
unsigned char ip[4];

int main()
{
    ip[0] = 192; ip[1] = 168; ip[2] = 1; ip[3] = 1;
    tiny_fmt(buf, "U0=%u UMAX=%u\r\n", 0, 65535);   tiny_con_puts(buf);
    tiny_fmt(buf, "DMIN=%d\r\n", -32768);         tiny_con_puts(buf);
    tiny_fmt(buf, "X=%x\r\n", 0xAB);              tiny_con_puts(buf);
    tiny_fmt(buf, "IP=%i\r\n", ip);               tiny_con_puts(buf);
    return 0;
}
