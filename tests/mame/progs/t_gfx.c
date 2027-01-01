/* gfx test: graphics mode, direct flush (target 0), then diff flush
   (target 0x0780), waiting for a key after each so the host can read the
   LCD. Then text mode, one line:
   "GFX <font rc> <bad font rc> <text_w> <line_pitch> <DS>
   <6x9 rc> <6x9 pitch> <6x9 text_w> <4x6 rc> <4x6 pitch> <4x6 text_w>". */
#include "t_util.h"
#include "pofo_gfx.h"
#include "pofo_pff.h"

/* PFF1, header 27, cell 8x4, codes 'A'..'B' */
static unsigned char font[27 + 2 * 4] = {
    'P', 'F', 'F', '1', 27, 8, 4, 'A', 'B', 1, 5,
    'T', 'e', 's', 't', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0xF0, 0x90, 0xF0, 0x90,
    0xE0, 0x90, 0xE0, 0x90
};
static unsigned char bmp[4] = { 0xF0, 0x90, 0x90, 0xF0 };
static unsigned char bad[27];

int rc, rcbad, w, lp;
int rc6, lp6, w6, rc4, lp4, w4;

static unsigned int get_ds()
{
#asm
    mov ax,ds
#endasm
}

static void draw_a()
{
    pofo_gfx_fill(0, 0, 8, 4, POFO_GFX_SET);
    pofo_gfx_rect(12, 0, 8, 5, POFO_GFX_SET);
    pofo_gfx_fill(24, 0, 8, 4, POFO_GFX_SET);
    pofo_gfx_fill(28, 0, 8, 4, POFO_GFX_XOR);
    pofo_gfx_pixel(40, 0, POFO_GFX_SET);
}

int main()
{
    pofo_gfx_mode(1);
    pofo_gfx_clip(0, 0, 239, 63);
    pofo_gfx_pattern(0x55AA);
    rcbad = pofo_gfx_font(bad);
    rc = pofo_gfx_font(font);
    pofo_gfx_clear(0);
    draw_a();
    pofo_gfx_flush(0, 63);
    t_getkey();

    pofo_gfx_target(0x0780);
    pofo_gfx_clear(0);
    draw_a();
    pofo_gfx_fill(0, 10, 16, 8, POFO_GFX_PAT);
    pofo_gfx_text(50, 10, "AB?", POFO_GFX_SET);
    pofo_gfx_bitmap(100, 10, 4, 4, bmp, 0);
    pofo_gfx_bitmap(-2, 30, 4, 4, bmp, bmp);
    pofo_gfx_pixel(239, 20, POFO_GFX_SET);
    pofo_gfx_pixel(0, 21, POFO_GFX_SET);
    w = pofo_gfx_text_w("ABAB");
    lp = pofo_gfx_line_pitch();
    pofo_gfx_flush(0, 63);
    t_getkey();

    rc6 = pofo_gfx_font(pofo_pff_6x9);
    lp6 = pofo_gfx_line_pitch();
    w6 = pofo_gfx_text_w("abcd");
    rc4 = pofo_gfx_font(pofo_pff_4x6);
    lp4 = pofo_gfx_line_pitch();
    w4 = pofo_gfx_text_w("abcd");

    pofo_gfx_target(0);
    pofo_gfx_mode(0);
    pofo_clear_screen();
    tiny_fmt(t_line, "GFX %d %d %d %d %u %d %d %d %d %d %d\r\n", rc, rcbad,
             w, lp, get_ds(), rc6, lp6, w6, rc4, lp4, w4);
    tiny_con_puts(t_line);
    return 0;
}
