/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

/* Internal: clip rectangle, inclusive (see pofo_gfx_clip). */
int pofo_gfx__cx0 = 0;
int pofo_gfx__cy0 = 0;
int pofo_gfx__cx1 = POFO_GFX_WIDTH - 1;
int pofo_gfx__cy1 = POFO_GFX_HEIGHT - 1;

void pofo_gfx_clip(x0, y0, x1, y1)
int x0;
int y0;
int x1;
int y1;
{
    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 >= POFO_GFX_WIDTH)
        x1 = POFO_GFX_WIDTH - 1;
    if (y1 >= POFO_GFX_HEIGHT)
        y1 = POFO_GFX_HEIGHT - 1;
    pofo_gfx__cx0 = x0;
    pofo_gfx__cy0 = y0;
    pofo_gfx__cx1 = x1;
    pofo_gfx__cy1 = y1;
}
