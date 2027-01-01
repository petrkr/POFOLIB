/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"
#include "pofo_gfx__int.h"

int pofo_gfx_line_pitch()
{
    return pofo_gfx__fnt ? pofo_gfx__fnt[10] : 0;
}
