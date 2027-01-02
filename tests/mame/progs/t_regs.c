/* Register preservation of every non-blocking library function.
   rg_set() loads SI/DI with sentinels and records BP/DS/SS, the function
   is called, rg_get() records them again. Built twice: default convention
   (SI, DI, BP, DS, SS must survive) and -C-c -C-f (caller-saves: only BP,
   DS, SS must survive, SI/DI changes are only counted). */
#include "t_util.h"
#include "pofo_box.h"
#include "pofo_dialog.h"
#include "pofo_menu.h"
#include "pofo_rom.h"
#include "pofo_disk.h"
#include "pofo_serial.h"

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
    CK("cursor", cm = pofo_screen_cursor(1));
    CK("cursor_restore", pofo_screen_cursor(cm));
    CK("screen_save", pofo_screen_save(POFO_COORD(5, 30), POFO_COORD(6, 38), sbuf));
    CK("draw_box", pofo_box_draw(POFO_COORD(5, 30), POFO_COORD(6, 38)));
    CK("draw_box_ex", pofo_box_draw_ex(POFO_COORD(5, 30), POFO_COORD(6, 38), POFO_BOX_DOUBLE, 0));
    CK("screen_restore", pofo_screen_restore(POFO_COORD(5, 30), POFO_COORD(6, 38), sbuf));
    CK("menu_getsize", pofo_menu_size(POFO_COORD(1, 2), mtext, 0, &out_br));
    CK("menu_draw", pofo_menu_draw(POFO_COORD(1, 2), mtext, 0, 0, 0, 0));
    CK("dialog_extent", pofo_dialog_extent(POFO_COORD(1, 2), "hi", "T"));
    CK("screen_goto", pofo_screen_goto(POFO_COORD(1, 0)));
    CK("cursor_get", pofo_screen_cursor(POFO_QUERY));
    CK("vpos", pofo_screen_vpos(POFO_QUERY));
    CK("vmove", pofo_screen_vmove(POFO_SCREEN_RIGHT, 1));
    CK("refresh", pofo_screen_flush());
    CK("status_on", pofo_screen_status_line(1, POFO_COORD(7, 0)));
    CK("status_off", pofo_screen_status_line(0, POFO_COORD(7, 0)));
    CK("rom_app", pofo_rom_app());
    CK("rom_tick", pofo_rom_tick_speed(POFO_QUERY));
    CK("rom_refresh", pofo_rom_refresh_state(POFO_QUERY));
    CK("rom_space", pofo_rom_space(POFO_QUERY));
    CK("rom_power", pofo_rom_power(POFO_QUERY));
    CK("rom_power_set", pofo_rom_power(0));
    CK("rom_language", pofo_rom_language(POFO_QUERY));
    CK("rom_bios_ver", pofo_rom_bios_version(b1, sizeof(b1)));
    CK("disk_size", pofo_disk_size());
    CK("disk_valid", pofo_disk_valid(0));
    CK("disk_setsize", pofo_disk_setsize(9999));
    CK("serial_params", pofo_serial_params());
    CK("serial_id", pofo_serial_id());
    CK("serial_setid", pofo_serial_setid(1, 0));
    CK("serial_preset", pofo_serial_preset(9, 0, 0));
    CK("serial_entry", pofo_serial_entry(9, b1));

#ifdef __CALLER_SAVES__
    tiny_fmt(t_line, "REGS CC N=%u BAD=%u SIDI=%u ES=%u\r\n", nfunc, nbad, nsidi, nes);
#else
    tiny_fmt(t_line, "REGS DEF N=%u BAD=%u ES=%u\r\n", nfunc, nbad, nes);
#endif
    tiny_con_puts(t_line);
    tiny_con_puts(bad);
    return 0;
}
