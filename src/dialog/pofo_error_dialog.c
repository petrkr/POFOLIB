#include "pofo_dialog.h"
#include "dialog_int.h"

int pofo_error_dialog(top_left, text)
unsigned int top_left;
char *text;
{
    return pofo__dialog_show(0x1400, top_left, 0, text);
}
