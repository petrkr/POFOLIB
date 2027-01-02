/* edit: enter an IPv4 address as text in the ROM line editor, parse it
   into unsigned char[4] and print it back with tiny_fmt's %i. The
   editor is repeated until the text is valid; ESC quits.
   Demonstrates pofo_edit_line. Modules: screen, edit, tiny. */
#include "pofo_screen.h"
#include "pofo_edit.h"
#include "tiny.h"

static unsigned int exit_keys[3] = { 0x000D, 0x001B, 0 };   /* Enter, ESC */
static char value[16] = "192.168.1.1";
static unsigned char addr[4];
static char out[40];

/* Parses "a.b.c.d" (each 0..255). Returns 1 when valid. */
static int parse_ipv4(text, ip)
char *text;
unsigned char *ip;
{
    int part;
    unsigned int n;
    int digits;

    for (part = 0; part < 4; part++) {
        n = 0;
        digits = 0;
        while (*text >= '0' && *text <= '9') {
            n = n * 10 + (*text++ - '0');
            if (++digits > 3 || n > 255)
                return 0;
        }
        if (digits == 0)
            return 0;
        ip[part] = (unsigned char)n;
        if (part < 3) {
            if (*text++ != '.')
                return 0;
        }
    }
    return *text == 0;
}

int main()
{
    int key;

    pofo_screen_clear();
    tiny_con_puts("edit: pofo_edit_line (IPv4)");
    do {
        key = pofo_edit_line(POFO_COORD(1, 0), "IPv4", "Address:", value, 15, 30,
                             POFO_EDIT_MODE_KEEP_ON_ENTRY, POFO_BOX_DOUBLE,
                             exit_keys);
        if (key == 0x001B) {
            pofo_screen_clear();
            return 0;
        }
    } while (!parse_ipv4(value, addr));

    pofo_screen_goto(POFO_COORD(5, 0));
    tiny_fmt(out, "Parsed: %i", addr);
    tiny_con_puts(out);
    return 0;
}
