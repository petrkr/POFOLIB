/* Single box rows 1..4 cols 0..9, double box rows 1..4 cols 15..24. */
#include "t_util.h"
#include "pofo_box.h"

int main()
{
    pofo_box_draw(POFO_COORD(1, 0), POFO_COORD(4, 9));
    pofo_box_draw_ex(POFO_COORD(1, 15), POFO_COORD(4, 24), POFO_BOX_DOUBLE, 0);
    pofo_screen_goto(POFO_COORD(5, 0));  /* END line goes here, prompt scrolls nothing */
    return 0;
}
