#ifndef POFO_MENU_H
#define POFO_MENU_H

#include "pofo.h"

/* Menu text and values built by the compiler (no run-time cost):
     static char text[] = POFO_MENU_TITLE("Setup")
         POFO_MENU_ITEM("Sound")
         POFO_MENU_ITEM("Speed");
     static char values[] = POFO_MENU_VALUE("On")
         POFO_MENU_VALUE("Fast");
   gives "Setup\0Sound\0Speed\0\0" and "On\0Fast\0\0" (the final \0 is
   the literal's own).
   Relies on adjacent string literal concatenation: compile the files
   that use these macros with bcc -ansi. Defining them costs nothing;
   without -ansi only a use fails, with a compile error. */
#define POFO_MENU_TITLE(s) s "\0"
#define POFO_MENU_ITEM(s) s "\0"
#define POFO_MENU_VALUE(s) s "\0"

/* Size of the box pofo_menu_show draws (computed here; INT 60h/AH=10h
   gets the width wrong when values are used, see docs/INT60H.md):
   pofo_menu_getsize(top_left, text, values, bottom_right_out).
   text is title\0item1\0...\0\0; top_left uses POFO_COORD(). values
   is value1\0value2\0...\0\0, one per item (no title entry), each
   shown right of its item (e.g. the item's current setting); 0 for
   none. The box is sized for both. The ROM does not clip the width:
   in 40x8 mode a box past column 39 wraps and garbles the screen, so
   keep COORD_COL(*bottom_right_out) < COORD_COL(pofo_screen_size())
   (see docs/INT60H.md). Returns bytes needed for a
   pofo_screen_save buffer covering this menu; *bottom_right_out gets
   the menu's bottom_right (POFO_COORD()). No hierarchy/nesting logic -
   this is one menu, one call. Caller must still call
   pofo_screen_save/restore around pofo_menu_show - the ROM does not
   auto-restore the screen underneath (see docs/INT60H.md). */
unsigned int pofo_menu_getsize();

/* INT 60h/AH=0Fh Menu Handling, interactive (double-line box):
   pofo_menu_show(top_left, text, values, top_line, selected, rows).
   text/values as in pofo_menu_getsize; top_line/selected is the
   initial scroll position and highlighted item. rows (0-31) limits the
   visible height in rows including borders; 0 = no limit, which
   overflows past the display on the native 40x8 mode (see
   docs/INT60H.md) - always set a limit there.
   Blocks until ESC or an item is picked; returns -1 on ESC, else
   POFO_COORD(top_line, selected_item). Afterwards the ROM leaves the
   menu box on screen, redrawn single-line ("inactive") - caller is
   responsible for pofo_screen_save/restore, same as
   pofo_message_dialog, and for any submenu/nesting flow (the ROM has
   none of its own). */
int pofo_menu_show();

/* Same call, draw-only (single-line box): pofo_menu_draw(top_left,
   text, values, top_line, selected, rows) draws the menu in its
   inactive look and returns at once. Useful to redraw a parent menu
   after restoring a screen area. A separate object from
   pofo_menu_show, so it costs nothing unless called. */
void pofo_menu_draw();

#endif
