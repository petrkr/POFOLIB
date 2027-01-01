/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

void pofo_gfx_hline(x, y, width, mode)
int x;
int y;
int width;
int mode;
{
    pofo_gfx_fill(x, y, width, 1, mode);
}
