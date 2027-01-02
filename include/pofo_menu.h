#ifndef POFO_MENU_H
#define POFO_MENU_H

#include "pofo.h"

/* Compile-time menu strings (adjacent literal concatenation: build with
   bcc -ansi):
     static char text[] = POFO_MENU_TITLE("Setup") POFO_MENU_ITEM("Sound");
     static char values[] = POFO_MENU_VALUE("On");
   gives "Setup\0Sound\0\0" and "On\0\0". */
#define POFO_MENU_TITLE(s) s "\0"
#define POFO_MENU_ITEM(s) s "\0"
#define POFO_MENU_VALUE(s) s "\0"

/* pofo_menu_size(top_left, text, values, bottom_right_out): computes the box
   pofo_menu_show draws (INT 60h/AH=10h is wrong with values, docs/INT60H.md).
   text = title\0item\0...\0\0; values = one string per item (no title),
   shown right of the item, or 0. Returns the pofo_screen_save buffer size;
   *bottom_right_out = POFO_COORD(). The ROM does not clip: keep the right
   column < columns of pofo_screen_size(). */
unsigned int pofo_menu_size();

/* pofo_menu_show(top_left, text, values, top_line, selected, rows): blocks
   until ESC or Enter. rows (0-31) = visible height incl. borders, 0 = no
   limit (overflows in 40x8: always set). Returns -1 on ESC, else
   POFO_COORD(top_line, selected). The ROM leaves the box on screen
   (single-line): caller saves/restores the screen; no nesting logic. */
int pofo_menu_show();

/* pofo_menu_draw(...): same arguments, draws the inactive (single-line) box
   and returns at once, e.g. to redraw a parent menu. */
void pofo_menu_draw();

#endif
