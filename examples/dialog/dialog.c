/* dialog: modal message dialog with the screen underneath saved and
   restored around it, then the self-erasing error dialog.
   Demonstrates pofo_dialog_extent, pofo_screen_save/restore,
   pofo_dialog_message, pofo_dialog_error.
   Modules: screen, dialog, tiny. */
#include "pofo_screen.h"
#include "pofo_dialog.h"
#include "tiny.h"

static void wait_key()
{
#asm
    mov ah,#8
    int $21
#endasm
}

char save[320];                 /* 40x8 screen, 1 byte per cell */

int main()
{
    unsigned int top_left;
    unsigned int bottom_right;
    int cursor;

    top_left = POFO_COORD(2, 6);
    pofo_screen_clear();
    tiny_con_puts("dialog: message, then error");
    pofo_screen_goto(POFO_COORD(6, 0));
    tiny_con_puts("press a key");

    bottom_right = pofo_dialog_extent(top_left, "Saved the\nscreen first.", "Info");
    if (POFO_SCREEN_SIZE(top_left, bottom_right) > sizeof(save))
        return 1;
    pofo_screen_save(top_left, bottom_right, save);
    cursor = pofo_screen_cursor(POFO_CURSOR_OFF);   /* ROM leaves it on */
    pofo_dialog_message(top_left, "Saved the\nscreen first.", "Info");
    wait_key();                                       /* draw-only dialog */
    pofo_screen_cursor(cursor);
    pofo_screen_restore(top_left, bottom_right, save);

    pofo_dialog_error(top_left, "Something\nfailed");  /* waits for a key */
    pofo_screen_goto(POFO_COORD(6, 0));
    tiny_con_puts("dialogs closed");
    return 0;
}
