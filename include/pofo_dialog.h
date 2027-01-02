#ifndef POFO_DIALOG_H
#define POFO_DIALOG_H

#include "pofo.h"

/* pofo_dialog_message(top_left, text, title): '\n' separates lines; title
   must not be 0 ("" = none). Returns 0 or POFO_NO_MEMORY. Draw-only: returns
   at once and does not restore the screen (see pofo_dialog_extent). The
   cursor stays visible. */
int pofo_dialog_message();

/* pofo_dialog_error(top_left, text): no title. Blocks until a key, then
   erases itself; hides the cursor meanwhile. Returns 0 or POFO_NO_MEMORY. */
int pofo_dialog_error();

/* pofo_dialog_extent(top_left, text, title): bottom_right POFO_COORD() of the
   message box, for pofo_screen_save/restore. Box = text lines + 2 rows,
   longest of title/text line + 4 columns. title may be 0. */
unsigned int pofo_dialog_extent();

#endif
