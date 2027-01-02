#ifndef POFO_BOX_H
#define POFO_BOX_H

#include "pofo.h"

/* INT 60h/AH=09h Draw Box, single line on page 0.
   pofo_box_draw(top, bottom): corners as POFO_COORD(). */
void pofo_box_draw();

/* INT 60h/AH=09h Draw Box with an explicit style (enum pofo_box_style)
   and video page: pofo_box_draw_ex(top, bottom, style, page).
   Separate object from pofo_box_draw, so each costs only when called. */
void pofo_box_draw_ex();

#endif
