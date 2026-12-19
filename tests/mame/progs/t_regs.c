/* Register preservation of every non-blocking library function.
   rg_set() loads SI/DI with sentinels and records BP/DS/SS, the function
   is called, rg_get() records them again. Built twice: default convention
   (SI, DI, BP, DS, SS must survive) and -C-c -C-f (caller-saves: only BP,
   DS, SS must survive, SI/DI changes are only counted). */
#include "t_util.h"
#include "pofo_box.h"
#include "pofo_dialog.h"
#include "pofo_menu.h"

#define SENT_SI 0x5A51
#define SENT_DI 0xD1D1

unsigned int rg_si, rg_di, rg_bp, rg_ds, rg_ss, rg_es;
unsigned int rg_bp0, rg_ds0, rg_ss0, rg_es0;
extern rg_set();
extern rg_get();

#asm
_rg_set:
    mov si,#0x5A51
    mov di,#0xD1D1
    mov _rg_bp0,bp
    mov _rg_ds0,ds
    mov _rg_ss0,ss
    mov ax,es
    mov _rg_es0,ax
    ret
_rg_get:
    mov _rg_si,si
    mov _rg_di,di
    mov _rg_bp,bp
    mov _rg_ds,ds
    mov _rg_ss,ss
    mov ax,es
    mov _rg_es,ax
    ret
#endasm

static unsigned int nfunc, nbad, nsidi, nes;
static char bad[120];
static char *badp = bad;

static void rg_nop()
{
}

static void rg_report(name)
char *name;
{
    char regs[24];
    char *p;
    int sidi;

    p = regs;
    if (rg_bp != rg_bp0) p = tiny_str_copy(p, "BP ");
    if (rg_ds != rg_ds0) p = tiny_str_copy(p, "DS ");
    if (rg_ss != rg_ss0) p = tiny_str_copy(p, "SS ");
    sidi = (rg_si != SENT_SI) || (rg_di != SENT_DI);
#ifdef __CALLER_SAVES__
    if (sidi) nsidi++;
#else
    if (rg_si != SENT_SI) p = tiny_str_copy(p, "SI ");
    if (rg_di != SENT_DI) p = tiny_str_copy(p, "DI ");
#endif
    *p = 0;
    nfunc++;
    /* ES is scratch for bcc but libdos string code assumes ES=DS:
       informational, not counted as BAD. */
    if (rg_es != rg_es0) {
        nes++;
        if (badp - bad < 70) {
            badp = tiny_str_copy(badp, "ES ");
            badp = tiny_str_copy(badp, name);
            badp = tiny_str_copy(badp, "\r\n");
        }
    }
    if (regs[0]) {
        nbad++;
        if (badp - bad < 70) {
            badp = tiny_str_copy(badp, "BAD ");
            badp = tiny_str_copy(badp, name);
            badp = tiny_str_copy(badp, " ");
            badp = tiny_str_copy(badp, regs);
            badp = tiny_str_copy(badp, "\r\n");
        }
    }
}

#define CK(name, call) rg_set(); call; rg_get(); rg_report(name)

char b1[48], b2[48];
unsigned char ip[4];
unsigned char sbuf[40];
unsigned int out_br;
char mtext[] = "T\0A\0B\0";
int cm;

int main()
{
    ip[0] = 192; ip[1] = 168; ip[2] = 1; ip[3] = 1;

    CK("ctl_nop", rg_nop());
    CK("str_len", tiny_str_len("abc"));
    CK("str_copy", tiny_str_copy(b1, "abc"));
    CK("mem_copy", tiny_mem_copy(b2, b1, 4));
    CK("con_write", tiny_con_write("", 0));
    CK("con_puts", tiny_con_puts(""));
    CK("fmt", tiny_fmt(b1, "%s %u %d %x %i", "a", 5, -5, 0x5A, ip));
    CK("put_hex2", tiny_put_hex2(b1, 0xAB));
    CK("put_udec", tiny_put_udec(b1, 12345));
    CK("cursor", cm = pofo_set_cursor_mode(1));
    CK("cursor_restore", pofo_set_cursor_mode(cm));
    CK("screen_save", pofo_screen_save(POFO_COORD(5, 30), POFO_COORD(6, 38), sbuf));
    CK("draw_box", pofo_draw_box(POFO_COORD(5, 30), POFO_COORD(6, 38)));
    CK("draw_box_ex", pofo_draw_box_ex(POFO_COORD(5, 30), POFO_COORD(6, 38), POFO_BOX_DOUBLE, 0));
    CK("screen_restore", pofo_screen_restore(POFO_COORD(5, 30), POFO_COORD(6, 38), sbuf));
    CK("menu_getsize", pofo_menu_getsize(POFO_COORD(1, 2), mtext, 0, &out_br));
    CK("menu_draw", pofo_menu_draw(POFO_COORD(1, 2), mtext, 0, 0, 0, 0));
    CK("dialog_extent", pofo_dialog_extent(POFO_COORD(1, 2), "hi", "T"));
    CK("gotoxy", pofo_gotoxy(0, 1));

#ifdef __CALLER_SAVES__
    tiny_fmt(t_line, "REGS CC N=%u BAD=%u SIDI=%u ES=%u\r\n", nfunc, nbad, nsidi, nes);
#else
    tiny_fmt(t_line, "REGS DEF N=%u BAD=%u ES=%u\r\n", nfunc, nbad, nes);
#endif
    tiny_con_puts(t_line);
    tiny_con_puts(bad);
    return 0;
}
