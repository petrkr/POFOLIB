/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

void pofo_gfx_vline(x, y, height, mode)
int x;
int y;
int height;
int mode;
{
    pofo_gfx_fill(x, y, 1, height, mode);
}
