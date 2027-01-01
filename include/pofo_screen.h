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

/* Portfolio INT 61h/AH=0Fh cursor mode. POFO_SCREEN_GET returns the
   current mode; a value of enum pofo_cursor_mode sets it and returns the
   previous one; any other value returns POFO_INVALID_CURSOR_MODE. */
int pofo_screen_cursor();

/* Virtual screen position: top left of the 40x8 window on the logical
   screen, as POFO_COORD(row, col) (INT 61h/AH=10h). POFO_SCREEN_GET
   returns it; otherwise it is set (row 0..17, column 0..40, not
   checked) and the previous position is returned. Meaningful in Static
   and Tracked PC mode. */
unsigned int pofo_screen_vpos();

/* Moves the virtual screen position by count lines/columns (0..127) in
   direction POFO_SCREEN_UP/DOWN/LEFT/RIGHT, clamped to the logical
   screen; like Alt+cursor, Static and Tracked PC mode only (INT 61h/
   AH=11h). */
#define POFO_SCREEN_UP    1
#define POFO_SCREEN_DOWN  2
#define POFO_SCREEN_LEFT  3
#define POFO_SCREEN_RIGHT 4
void pofo_screen_vmove();

/* Copies the video RAM (B000h) to the LCD (INT 61h/AH=12h). */
void pofo_refresh_screen();

/* Shows (enable != 0) or removes (0) the 38-character system status line
   at pos = POFO_COORD(row, col) of the logical screen, like the LOCK key
   (INT 61h/AH=2Eh). Remove it with the same pos it was shown at: the
   text it covered is put back there. */
void pofo_screen_status_line();

/* INT 10h/AH=02h cursor position: pofo_gotoxy(x, y) = column, row. */
void pofo_gotoxy();

/* top_left/bottom_right use POFO_COORD(), inclusive. buffer is caller-owned
   (static or malloc'd, at least POFO_SCREEN_SIZE(top_left, bottom_right)
   bytes) and must be passed to both calls; freeing it (if malloc'd) is the
   caller's responsibility once it's no longer needed. */
void pofo_screen_save();
void pofo_screen_restore();

#endif
