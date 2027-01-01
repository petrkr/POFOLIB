/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

/* Internal: VRAM offset all drawing functions add (see pofo_gfx_target). */
unsigned int pofo_gfx__tgt = 0;

void pofo_gfx_target(offset)
unsigned int offset;
{
    pofo_gfx__tgt = offset;
}
