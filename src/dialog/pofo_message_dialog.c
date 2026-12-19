#include "pofo_dialog.h"
#include "dialog_int.h"

int pofo_message_dialog(top_left, text, title)
unsigned int top_left;
char *text;
char *title;
{
    return pofo__dialog_show(0x1200, top_left, title, text);
}
