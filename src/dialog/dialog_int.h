#ifndef DIALOG_INT_H
#define DIALOG_INT_H

/* Library-internal declarations, not part of the public API. */

/* Longest title\0text\0\0 segment list a dialog can take. */
#define POFO_DIALOG_TEXT_MAX 96

/* Shared body of pofo_message_dialog/pofo_error_dialog: action is the
   INT 60h AX value (0x1200 / 0x1400); title may be 0. */
int pofo__dialog_show();

#endif
