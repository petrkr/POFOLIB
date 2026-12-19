#ifndef POFO_MENU_H
#define POFO_MENU_H

#include "pofo.h"

/* INT 60h/AH=10h Box Area Calculation:
   pofo_menu_getsize(top_left, text, defaults, bottom_right_out).
   text is title\0item1\0...\0\0; top_left uses POFO_COORD(). defaults
   may be 0 (no defaults text). Returns bytes needed for a
   pofo_screen_save buffer covering this menu; *bottom_right_out gets
   the menu's bottom_right (POFO_COORD()). No hierarchy/nesting logic -
   this is one menu, one call. Caller must still call
   pofo_screen_save/restore around pofo_menu_show - the ROM does not
   auto-restore the screen underneath (see docs/INT60H.md). */
unsigned int pofo_menu_getsize();

/* INT 60h/AH=0Fh Menu Handling:
   pofo_menu_show(top_left, text, defaults, top_line, selected,
   type_depth). text/defaults as in pofo_menu_getsize.
   type_depth: AL bits 0-2 = box type, bits 3-7 = visible-height limit
   in rows including borders (0 = no limit - overflows past the display
   on the native 40x8 mode, see docs/INT60H.md; always set an explicit
   limit there).
   - POFO_BOX_DOUBLE: interactive. Blocks until ESC or an item is
     picked; returns -1 on ESC, else POFO_COORD(top_line,
     selected_item). Afterwards the ROM leaves the menu box on screen,
     redrawn single-line ("inactive") - caller is responsible for pofo_screen_save/restore,
     same as pofo_message_dialog, and for any submenu/nesting flow (the
     ROM has none of its own).
   - POFO_BOX_SINGLE: draw-only. Draws the menu as a single-line box
     and returns at once, AX is meaningless. Useful to redraw a menu
     (e.g. a parent menu after restoring a screen area) in its inactive
     look; the ROM itself leaves a menu in this look after a pick. */
int pofo_menu_show();

#endif
