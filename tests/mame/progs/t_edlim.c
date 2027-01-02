/* Title + prompt over the 253 char limit: pofo_edit_line must return
   POFO_EDIT_TEXT_TOO_LONG without showing UI, leave value alone and
   leave the stack intact. Prints "<total> <ret> <value kept>" per case. */
#include "t_util.h"
#include "pofo_edit.h"

unsigned int exit_keys[3] = { 0x000D, 0x001B, 0 };
char a[1100], b[600], v[8];

static void fill(s, n)
char *s;
int n;
{
    int i;

    for (i = 0; i < n; i++)
        s[i] = 'x';
    s[n] = 0;
}

static void edit(la, lb, nl)
int la, lb, nl;
{
    int r;

    fill(a, la);
    fill(b, lb);
    v[0] = 'k'; v[1] = 'e'; v[2] = 'e'; v[3] = 'p'; v[4] = 0;
    r = pofo_edit_line(POFO_COORD(2, 2), a, b, v, 7, 20,
                       POFO_EDIT_MODE_CLEAR_ON_ENTRY, POFO_BOX_SINGLE,
                       exit_keys);
    tiny_fmt(t_line, "%u %d %s", la + lb, r, v);
    tiny_con_puts(t_line);
    if (nl)
        tiny_con_puts("\r\n");
}

int main()
{
    pofo_screen_goto(POFO_COORD(1, 0));
    edit(254, 0, 1);
    edit(0, 254, 1);
    edit(127, 127, 1);
    edit(256, 256, 1);
    edit(1000, 0, 0);
    tiny_con_puts(" OK");
    return 0;
}
