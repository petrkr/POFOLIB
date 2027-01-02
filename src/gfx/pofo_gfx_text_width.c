/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"
#include "pofo_gfx__int.h"

int pofo_gfx_text_width(str)
unsigned char *str;
{
    unsigned char *s;

    if (!pofo_gfx__fnt)
        return 0;
    for (s = str; *s; s++)
        ;
    return (s - str) * pofo_gfx__fnt[5];
}
