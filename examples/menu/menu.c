/* menu: two-level menu built on the ROM menu call, which has no
   nesting of its own. An explicit stack holds, per level, the menu's
   position, its text, the selection state and the screen area saved
   under it. A pick that opens a submenu pushes a level, ESC pops one
   (restoring that level's area, which uncovers the parent's box
   again), a leaf pick or ESC on level 0 unwinds everything.
   After a pick the ROM itself leaves the parent drawn single-line
   ("inactive") while the submenu is open; going back shows it
   interactive again. The type_depth limit is a visible height in rows (borders
   included), not a nesting depth: always set it on 40x8.
   Demonstrates pofo_menu_getsize, pofo_menu_show, screen save/restore.
   Modules: screen, menu, tiny (output). */
#include "pofo_screen.h"
#include "pofo_menu.h"
#include "tiny.h"

#define LEVELS 2
#define SAVE_MAX 100
#define MENU_ROWS 6     /* visible height limit incl. borders, fits 40x8 */
/* DOUBLE = interactive (SINGLE would only draw and return at once). */
#define MENU_TYPE_DEPTH ((MENU_ROWS << 3) | POFO_BOX_DOUBLE)

struct level {
    unsigned int top_left;
    unsigned int bottom_right;
    char *text;
    unsigned char top_line;
    unsigned char selected;
    unsigned char shown;        /* area under the box is in save[] */
    char save[SAVE_MAX];
};

static struct level stack[LEVELS];
static char out[48] = "picked: nothing (ESC)";

static char *main_menu = "Main\0File\0Tools\0Quit\0\0";
static char *file_menu = "File\0Open\0Save\0\0";
static char *tools_menu = "Tools\0Sort\0Find\0Count\0\0";

/* Puts the level on the stack; nothing is drawn yet. */
static void push(lv, top_left, text)
struct level *lv;
unsigned int top_left;
char *text;
{
    lv->top_left = top_left;
    lv->text = text;
    lv->top_line = 0;
    lv->selected = 0;
    lv->shown = 0;
}

/* Brings back the screen under the level's box. */
static void pop(lv)
struct level *lv;
{
    pofo_screen_restore(lv->top_left, lv->bottom_right, lv->save);
    lv->shown = 0;
}

int main()
{
    int depth;
    int r;
    struct level *lv;

    pofo_clear_screen();
    tiny_con_puts("menu: two levels, ESC = back");
    depth = 0;
    push(&stack[0], POFO_COORD(1, 0), main_menu);

    for (;;) {
        lv = &stack[depth];
        if (!lv->shown) {
            if (pofo_menu_getsize(lv->top_left, lv->text, 0, &lv->bottom_right) > SAVE_MAX)
                break;
            pofo_screen_save(lv->top_left, lv->bottom_right, lv->save);
            lv->shown = 1;
        }
        r = pofo_menu_show(lv->top_left, lv->text, 0, lv->top_line,
                           lv->selected, MENU_TYPE_DEPTH);
        if (r == -1) {                  /* ESC: back one level */
            pop(lv);
            if (depth == 0)
                break;
            depth--;
            continue;
        }
        lv->top_line = POFO_HIGH_BYTE(r);
        lv->selected = POFO_LOW_BYTE(r);

        if (depth == 0 && lv->selected < 2) {   /* open a submenu */
            push(&stack[1], POFO_COORD(2, 8),
                 lv->selected == 0 ? file_menu : tools_menu);
            depth = 1;
            continue;
        }
        tiny_fmt(out, "picked: level %d item %d", depth, lv->selected);
        break;
    }

    while (depth >= 0) {                /* unwind whatever is still shown */
        if (stack[depth].shown)
            pop(&stack[depth]);
        depth--;
    }
    pofo_gotoxy(0, 6);
    tiny_con_puts(out);
    return 0;
}
