#ifndef POFO_DIALOG_H
#define POFO_DIALOG_H

#include "pofo.h"

/* pofo_message_dialog(top_left, text, title): text/title are
   zero-terminated strings; top_left uses POFO_COORD(). '\n' in text
   separates lines. title must not be 0 (use "" for an empty title).
   Returns 0, or POFO_NO_MEMORY.
   Draw-only: returns at once (wait for a key yourself) and does not
   restore the screen (use pofo_dialog_extent + pofo_screen_save/restore).
   The ROM leaves the cursor visible (blinking) - turn it off around the
   dialog with pofo_set_cursor_mode() if it bothers. */
int pofo_message_dialog();

/* pofo_error_dialog(top_left, text): no title - text is
   "Line one\nLine two" or a plain sentence. Blocks until a key, then
   erases itself (no save/restore needed); the ROM hides the cursor
   while it is shown. Returns 0, or POFO_NO_MEMORY. */
int pofo_error_dialog();

/* pofo_dialog_extent(top_left, text, title): bottom_right
   (POFO_COORD()) of the box pofo_message_dialog would draw - use with
   pofo_screen_save/restore before showing it. The ROM draws the title
   inside the top border, so the box is (text lines + 2) rows tall and
   (longest of title and text line) + 4 columns wide; '\n' separates
   lines. title may be 0 (as in the error dialog) and then counts as
   empty. */
unsigned int pofo_dialog_extent();

#endif
