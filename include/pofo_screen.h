#ifndef POFO_SCREEN_H
#define POFO_SCREEN_H

#include "pofo.h"

/* Clears the 40x8 screen and homes the cursor (like CLS). */
void pofo_screen_clear();

/* Display modes (INT 61h/AH=0Eh). PC modes show a 40x8 window of a logical
   80x25 screen (Static: Alt+cursor moves it; Tracked: follows the cursor).
   A program starts in the Setup "External Mode"; the ROM restores the mode
   on exit; Setup settings are never changed. */
#define POFO_SCREEN_80X25    0x00   /* Static PC */
#define POFO_SCREEN_40X8     0x01   /* Normal */
#define POFO_SCREEN_TRACKED  0x02   /* Tracked PC */
#define POFO_SCREEN_GRAPHICS 0x80

/* pofo_screen_mode(mode): POFO_QUERY = get; POFO_SCREEN_* = set, returns the
   previous mode; else POFO_INVALID_SCREEN_MODE. Switching to 40x8 with the
   cursor/window off the 40x8 area clears the screen. */
int pofo_screen_mode();

/* Logical screen size as POFO_COORD(rows, cols): 8x40 Normal, 25x80 PC and
   Graphics modes (INT 61h/AH=0Dh). */
unsigned int pofo_screen_size();

/* pofo_screen_cursor(mode): POFO_QUERY = get; enum pofo_cursor_mode = set,
   returns the previous mode; else POFO_INVALID_CURSOR_MODE. */
int pofo_screen_cursor();

/* pofo_screen_vpos(pos): top left of the 40x8 window on the logical screen,
   POFO_COORD(row 0..17, col 0..40), not checked. POFO_QUERY = get; else set.
   Returns the previous position. PC modes only. */
unsigned int pofo_screen_vpos();

/* pofo_screen_vmove(direction, count): moves the window by count (0..127)
   lines/columns, clamped; like Alt+cursor, PC modes only. */
#define POFO_SCREEN_UP    1
#define POFO_SCREEN_DOWN  2
#define POFO_SCREEN_LEFT  3
#define POFO_SCREEN_RIGHT 4
void pofo_screen_vmove();

/* Copies video RAM (B000h) to the LCD (INT 61h/AH=12h). */
void pofo_screen_flush();

/* pofo_screen_status_line(enable, pos): shows (enable != 0) or removes the
   38-character status line at pos = POFO_COORD(row, col), like the LOCK key.
   Remove it with the same pos: the covered text is put back there. */
void pofo_screen_status_line();

/* pofo_screen_goto(POFO_COORD(row, col)): INT 10h/AH=02h cursor position. */
void pofo_screen_goto();

/* pofo_screen_save(top_left, bottom_right, buffer) and
   pofo_screen_restore(...) with the same arguments: inclusive POFO_COORD()
   corners; buffer is caller-owned, at least POFO_SCREEN_SIZE() bytes. */
void pofo_screen_save();
void pofo_screen_restore();

#endif
