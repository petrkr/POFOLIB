/* SPDX-License-Identifier: MIT */
#ifndef POFO_GFX__INT_H
#define POFO_GFX__INT_H

/* Internal. Current font: pointer to PFF1 data (see pofo_gfx.h), or 0. */
extern unsigned char *pofo_gfx__fnt;

/* Internal clip rectangle (inclusive, within the screen) and pattern. */
extern int pofo_gfx__cx0, pofo_gfx__cy0, pofo_gfx__cx1, pofo_gfx__cy1;
extern unsigned int pofo_gfx__pat;

#endif
