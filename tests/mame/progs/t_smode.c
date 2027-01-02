/* pofo_screen_mode/pofo_screen_size: sets 80x25 (Static PC), Tracked
   PC, Graphics and back to 40x8, reading back mode and logical size
   each time; an invalid mode is rejected. Prints, back in 40x8, two
   entries per line: "I 0 <mode> <size>" (initial), per set
   "S|T|G|N <old> <mode> <size>", then "X <ret of mode 3> <mode>". */
#include "t_util.h"

int m[5], o[5], x, xm;
unsigned int z[5];
static int set[4] = { POFO_SCREEN_80X25, POFO_SCREEN_TRACKED,
                      POFO_SCREEN_GRAPHICS, POFO_SCREEN_40X8 };
static char *tag[5] = { "I", "S", "T", "G", "N" };

int main()
{
    int i;

    m[0] = pofo_screen_mode(POFO_QUERY);
    z[0] = pofo_screen_size();
    for (i = 0; i < 4; i++) {
        o[i + 1] = pofo_screen_mode(set[i]);
        m[i + 1] = pofo_screen_mode(POFO_QUERY);
        z[i + 1] = pofo_screen_size();
    }
    x = pofo_screen_mode(3);
    xm = pofo_screen_mode(POFO_QUERY);
    pofo_screen_goto(POFO_COORD(1, 0));
    for (i = 0; i < 5; i++) {
        tiny_fmt(t_line, "%s %d %d %ux%u", tag[i], o[i], m[i],
                 POFO_COORD_ROW(z[i]), POFO_COORD_COL(z[i]));
        tiny_con_puts(t_line);
        tiny_con_puts(i & 1 ? "\r\n" : " ");
    }
    tiny_fmt(t_line, "X %d %d\r\n", x, xm);
    tiny_con_puts(t_line);
    return 0;
}
