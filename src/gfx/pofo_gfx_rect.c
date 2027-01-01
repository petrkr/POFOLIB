/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

void pofo_gfx_rect(x, y, width, height, mode)
int x;
int y;
int width;
int height;
int mode;
{
    if (width <= 0 || height <= 0)
        return;
    pofo_gfx_fill(x, y, width, 1, mode);
    if (height > 1)
        pofo_gfx_fill(x, y + height - 1, width, 1, mode);
    if (height > 2) {
        pofo_gfx_fill(x, y + 1, 1, height - 2, mode);
        if (width > 1)
            pofo_gfx_fill(x + width - 1, y + 1, 1, height - 2, mode);
    }
}
