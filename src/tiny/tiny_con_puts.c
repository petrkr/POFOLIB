#include "tiny.h"

void tiny_con_puts(text)
char *text;
{
    tiny_con_write(text, tiny_str_len(text));
}
