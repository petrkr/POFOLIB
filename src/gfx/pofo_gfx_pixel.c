/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

void pofo_gfx_pixel(x, y, mode)
int x;
int y;
int mode;
{
    pofo_gfx_fill(x, y, 1, 1, mode);
}
