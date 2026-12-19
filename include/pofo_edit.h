#ifndef POFO_EDIT_H
#define POFO_EDIT_H

#include "pofo.h"

/* INT 60h/AH=01h:
   pofo_line_edit(top_left, title, prompt, value, max, width, mode,
   window, exit_keys)
   top_left uses POFO_COORD(); title/prompt must be non-NULL; use ""
   for an empty value. value needs max + 1 B and is both input default
   and output. Its default is retained only with mode 0; mode 2 clears it
   on entry (enum pofo_edit_mode). window is enum pofo_edit_box.
   Returns the exit key AX, or POFO_EDIT_TEXT_TOO_LONG if title +
   prompt exceeds 253 bytes. */
int pofo_line_edit();

#endif
