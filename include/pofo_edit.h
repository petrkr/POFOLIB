#ifndef POFO_EDIT_H
#define POFO_EDIT_H

#include "pofo.h"

/* pofo_edit_line(top_left, title, prompt, value, max, width, mode, window,
   exit_keys): INT 60h/AH=01h. title/prompt non-NULL ("" = none); value needs
   max + 1 bytes, is default and result (kept only with mode 0; see enum
   pofo_edit_mode); window is enum pofo_edit_box or a box style. Returns the
   exit key, or POFO_EDIT_TEXT_TOO_LONG if title + prompt exceed 253 bytes. */
int pofo_edit_line();

#endif
