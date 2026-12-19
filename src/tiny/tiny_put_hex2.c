#include "tiny.h"

static char hex_digits[] = "0123456789ABCDEF";

char *tiny_put_hex2(out, value)
char *out;
unsigned char value;
{
    *out++ = hex_digits[value >> 4];
    *out++ = hex_digits[value & 15];
    return out;
}
