/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

/* Internal: pattern of POFO_GFX_PAT fills (see pofo_gfx_pattern). */
unsigned int pofo_gfx__pat = 0;

void pofo_gfx_pattern(pattern)
unsigned int pattern;
{
    pofo_gfx__pat = pattern;
}
