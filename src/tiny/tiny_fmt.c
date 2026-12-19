#include "tiny.h"

/* Same as bcc's <stdarg.h>, minus its #warning about the first argument
   living in a register under -C-f: tiny_fmt() only ever takes the address
   of its second argument, which is always on the stack. */
typedef char *va_list;
#define va_start(ap, p) (ap = (char *)(&(p) + 1))
#define va_arg(ap, type) ((type *)(ap += sizeof(type)))[-1]

char *tiny_fmt(out, format)
char *out;
char *format;
{
    va_list ap;
    char c;
    int value;
    unsigned char *quad;
    int i;

    va_start(ap, format);
    for (;;) {
        c = *format++;
        if (c == 0)
            break;
        if (c != '%') {
            *out++ = c;
            continue;
        }
        c = *format++;
        switch (c) {
        case 's':
            out = tiny_str_copy(out, va_arg(ap, char *));
            break;
        case 'u':
            out = tiny_put_udec(out, va_arg(ap, unsigned int));
            break;
        case 'd':
            value = va_arg(ap, int);
            if (value < 0) {
                *out++ = '-';
                value = -value;
            }
            out = tiny_put_udec(out, value);
            break;
        case 'x':
            out = tiny_put_hex2(out, va_arg(ap, int));
            break;
        case 'i':
            quad = va_arg(ap, unsigned char *);
            for (i = 0; i < 4; i++) {
                if (i != 0)
                    *out++ = '.';
                out = tiny_put_udec(out, *quad++);
            }
            break;
        default:
            /* Unknown conversion (or "%%"): emit the character itself. */
            *out++ = c;
            break;
        }
    }
    *out = 0;
    return out;
}
