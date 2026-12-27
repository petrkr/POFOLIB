#ifndef POFO_SCREEN_H
#define POFO_SCREEN_H

#include "pofo.h"

/* Like DOS CLS: clears the 40x8 screen and homes the cursor to 0,0. */
void pofo_clear_screen();

/* Display modes (INT 61h/AH=0Eh). Static PC and Tracked PC show a 40x8
   window of a logical 80x25 screen; the window moves with Alt+cursor
   (Static) or follows the cursor (Tracked). A program starts in the
   Setup "External Mode" and the ROM restores the mode itself when the
   program exits; a changed mode does not change the Setup settings. */
#define POFO_SCREEN_80X25    0x00   /* Static PC */
#define POFO_SCREEN_40X8     0x01   /* Normal */
#define POFO_SCREEN_TRACKED  0x02   /* Tracked PC */
#define POFO_SCREEN_GRAPHICS 0x80
#define POFO_SCREEN_GET      -1

/* pofo_screen_mode(mode): POFO_SCREEN_GET returns the current mode;
   a POFO_SCREEN_* mode sets it and returns the previous one; any other
   value returns POFO_INVALID_SCREEN_MODE. Switching to 40x8 with the
   cursor or window off the 40x8 area clears the screen and homes the
   cursor. No restore needed before exit (see above). */
int pofo_screen_mode();

/* Logical screen size as POFO_COORD(rows, cols): 8x40 in Normal mode,
   25x80 in Static/Tracked PC mode (INT 61h/AH=0Dh). In Graphics mode it
   still reports 25x80. Use it to fit text/menus to the visible width. */
unsigned int pofo_screen_size();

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
