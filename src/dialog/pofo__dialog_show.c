#include "pofo_dialog.h"
#include "dialog_int.h"
#include "tiny.h"

static unsigned int pofo_dialog_top_left;
static unsigned int pofo_dialog_action;
static char pofo_dialog_text[POFO_DIALOG_TEXT_MAX];

/* Shared body of both dialogs. Builds the ROM's segment list in
   pofo_dialog_text - title\0 only when a title is given (AH=12h always
   needs one, even empty; AH=14h has no title concept, confirmed by
   direct test), then the text with '\n' turned into the \0 line
   separator ('\n' itself isn't a line break to the ROM), then the
   final \0 - and runs the INT 60h call. Returns 0, or POFO_NO_MEMORY
   if the texts don't fit. */
int pofo__dialog_show(action, top_left, title, text)
unsigned int action;
unsigned int top_left;
char *title;
char *text;
{
    char *p;
    char c;
    unsigned int length;

    length = tiny_str_len(text) + 3;
    if (title != 0)
        length += tiny_str_len(title);
    if (length > POFO_DIALOG_TEXT_MAX)
        return POFO_NO_MEMORY;

    p = pofo_dialog_text;
    if (title != 0)
        p = tiny_str_copy(p, title) + 1;
    do {
        c = *text++;
        *p++ = (c == '\n') ? 0 : c;
    } while (c != 0);
    *p = 0;

    pofo_dialog_action = action;
    pofo_dialog_top_left = top_left;

#asm
#if !__CALLER_SAVES__
    push si
    push di
#endif
    mov ax,_pofo_dialog_action
    xor bx,bx
    mov cx,#1
    mov dx,_pofo_dialog_top_left
    mov si,#_pofo_dialog_text
    int 0x60
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
#endasm

    return 0;
}
