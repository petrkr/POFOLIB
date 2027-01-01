/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"
#include "pofo_gfx__int.h"

unsigned char *pofo_gfx__fnt = 0;

/* Sets the current font; returns 0 on success, 1 if ptr is not a
   supported PFF1 font (the previous font stays active). */
int pofo_gfx_font(p)
unsigned char *p;
{
    if (p[0] != 'P' || p[1] != 'F' || p[2] != 'F' || p[3] != '1')
        return 1;
    /* header >= 27 bytes, width 1..8, height >= 1, first <= last,
       row-major layout */
    if (p[4] < 27 || p[5] < 1 || p[5] > 8 || p[6] < 1 || p[7] > p[8] ||
        p[9] != 1)
        return 1;
    pofo_gfx__fnt = p;
    return 0;
}
