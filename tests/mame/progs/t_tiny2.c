/* tiny_fmt conversions and tiny_put_udec / tiny_put_hex2 called directly:
   edge values, one result line each (4 rows, fits 40x8). */
#include "tiny.h"

char buf[48];
unsigned char ip0[4], ip1[4], ip2[4];

static void emit()
{
    tiny_con_puts(buf);
    tiny_con_puts("\r\n");
}

int main()
{
    char *p;

    ip1[0] = 255; ip1[1] = 255; ip1[2] = 255; ip1[3] = 255;
    ip2[0] = 10; ip2[1] = 0; ip2[2] = 2; ip2[3] = 15;

    tiny_fmt(buf, "%u %u|%d %d %d %d %d", 0, (unsigned)65535, 0, 1, -1, 32767, -32768);
    emit();
    tiny_fmt(buf, "X=%x,%x,%x I=%i,%i", 0x00, 0x0A, 0xFF, ip0, ip2);
    emit();
    tiny_fmt(buf, "I=%i S=[%s][%s] T=a%u-b%%c", ip1, "", "ab", 7);
    emit();

    p = tiny_fmt(buf, "D=");
    p = tiny_put_udec(p, 0);     *p++ = ',';
    p = tiny_put_udec(p, 9);     *p++ = ',';
    p = tiny_put_udec(p, 10);    *p++ = ',';
    p = tiny_put_udec(p, (unsigned)65535); *p++ = ' ';
    p = tiny_fmt(p, "H=");
    p = tiny_put_hex2(p, 0x00);  *p++ = ',';
    p = tiny_put_hex2(p, 0x0F);  *p++ = ',';
    p = tiny_put_hex2(p, 0xF0);  *p++ = ',';
    p = tiny_put_hex2(p, 0xFF);
    *p = 0;
    emit();
    return 0;
}
