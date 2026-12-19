#ifndef POFO_DIALOG_H
#define POFO_DIALOG_H

#include "pofo.h"

/* pofo_message_dialog(top_left, text, title): text/title are
   zero-terminated strings; top_left uses POFO_COORD(). '\n' in text
   separates lines. Returns 0, or POFO_NO_MEMORY. */
int pofo_message_dialog();

/* pofo_error_dialog(top_left, text): no title - text is
   "Line one\nLine two" or a plain sentence. Self-erasing on keypress,
   no save/restore needed. Returns 0, or POFO_NO_MEMORY. */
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
