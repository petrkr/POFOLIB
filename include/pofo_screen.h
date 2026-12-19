#ifndef POFO_SCREEN_H
#define POFO_SCREEN_H

#include "pofo.h"

/* Like DOS CLS: clears the 40x8 screen and homes the cursor to 0,0. */
void pofo_clear_screen();

/* Portfolio INT 61h/AH=0Fh cursor mode. Returns the previous mode, or
   POFO_INVALID_CURSOR_MODE for a value outside enum pofo_cursor_mode. */
int pofo_set_cursor_mode();

/* INT 10h/AH=02h cursor position: pofo_gotoxy(x, y) = column, row. */
void pofo_gotoxy();

/* top_left/bottom_right use POFO_COORD(), inclusive. buffer is caller-owned
   (static or malloc'd, at least POFO_SCREEN_SIZE(top_left, bottom_right)
   bytes) and must be passed to both calls; freeing it (if malloc'd) is the
   caller's responsibility once it's no longer needed. */
void pofo_screen_save();
void pofo_screen_restore();

#endif
