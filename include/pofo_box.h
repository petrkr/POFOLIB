#ifndef POFO_BOX_H
#define POFO_BOX_H

#include "pofo.h"

/* pofo_box_draw(top, bottom): single-line box on page 0 (INT 60h/AH=09h);
   corners as POFO_COORD(). */
void pofo_box_draw();

/* pofo_box_draw_ex(top, bottom, style, page): style is enum pofo_box_style. */
void pofo_box_draw_ex();

#endif
