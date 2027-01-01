/* Destroys the card in A: (run only in a MAME of its own). Prints
   "B <A: valid> <size of C:>", formats A: with the registers SI, DI and
   BP checked, tries format of drive 2 (no effect) and prints
   "A <A: valid> <size of C:> <format ret> <drive 2 ret> <regs>", where
   regs is "ok" or the names of the changed registers. */
#include "t_util.h"
#include "pofo_disk.h"

unsigned int r_si, r_di, r_bp, r_bp0;
int fr;
extern rg_set();
extern rg_get();

#asm
_rg_set:
    mov si,#0x5A51
    mov di,#0xD1D1
    mov _r_bp0,bp
    ret
_rg_get:
    mov _r_si,si
    mov _r_di,di
    mov _r_bp,bp
    ret
#endasm

/* 1 if SI (not caller-saves), DI and BP kept their values through pofo_disk_format(0) */
static int cksum()
{
    rg_set();
    fr = pofo_disk_format(0);
    rg_get();
#ifdef __CALLER_SAVES__
    return r_di == 0xD1D1 && r_bp == r_bp0;
#else
    return r_si == 0x5A51 && r_di == 0xD1D1 && r_bp == r_bp0;
#endif
}

int main()
{
    int ok, f2;
    unsigned int s;

    tiny_fmt(t_line, "B %d %u\r\n", pofo_disk_valid(0), pofo_disk_size());
    tiny_con_puts(t_line);
    ok = cksum();
    f2 = pofo_disk_format(2);
    s = pofo_disk_size();
    tiny_fmt(t_line, "A %d %u %d %d %s\r\n", pofo_disk_valid(0), s, fr, f2,
             ok ? "ok" : "BAD");
    tiny_con_puts(t_line);
    return 0;
}
