/* SPDX-License-Identifier: MIT */
/* Video RAM layout: the back buffer at B000:0780 is distinct from the
   front copy at B000:0000, and the ROM refresh (INT 61h Fn 12h) shows
   only 0000-077Fh on the LCD.
   a) B000:0780-0FFF is writable and distinct from B000:0000-077F.
   b) mirror probing (reported only).
   c) graphics mode: 0000-077F = 0xFF, 0780-0FFF = 0x00; the LCD is still
      blank at the first key, dark after the second (ROM refresh).
   d) INT 61h Fn 1Fh refresh state: read, disable, read, restore.
   Output: "a bad lo=.. hi=..", "b ..", "d ..", "pass=1 fail=0". */
#include "pofo_screen.h"
#include "pofo_gfx.h"
#include "tiny.h"

static char buf[64];

static unsigned int peek(seg, off)
unsigned int seg;
unsigned int off;
{
#asm
#if __FIRST_ARG_IN_AX__
    mov es,ax
    mov bx,sp
    mov bx,2[bx]
#else
    mov bx,sp
    mov es,2[bx]
    mov bx,4[bx]
#endif
    seg es
    mov al,[bx]
    xor ah,ah
#endasm
}

static void poke(seg, off, val)
unsigned int seg;
unsigned int off;
unsigned int val;
{
#asm
#if __FIRST_ARG_IN_AX__
    mov es,ax
    mov bx,sp
    mov ax,4[bx]
    mov bx,2[bx]
#else
    mov bx,sp
    mov es,2[bx]
    mov ax,6[bx]
    mov bx,4[bx]
#endif
    seg es
    mov [bx],al
#endasm
}

/* Fn 1Fh AL=0: returns AX as left by the ROM. */
static unsigned int get_refresh_ax()
{
#asm
    mov ax,#$1F00
    int $61
#endasm
}

/* Fn 1Fh AL=0: returns DH << 8 | DL. */
static unsigned int get_refresh()
{
#asm
    mov ax,#$1F00
    int $61
    mov al,dl
    mov ah,dh
#endasm
}

/* Fn 1Fh AL=1: DH = refresh on NMI, DL = refresh on keys (bit 7 = keep). */
static void set_refresh(nmi, keys)
unsigned int nmi;
unsigned int keys;
{
#asm
#if __FIRST_ARG_IN_AX__
    mov dh,al
    mov bx,sp
    mov dl,2[bx]
#else
    mov bx,sp
    mov dh,2[bx]
    mov dl,4[bx]
#endif
    mov ax,#$1F01
    int $61
#endasm
}

static void rom_refresh()
{
#asm
    mov ah,#$12
    int $61
#endasm
}

static void wait_key()
{
#asm
    mov ah,#8
    int $21
#endasm
}

static void out(s)
char *s;
{
    tiny_con_puts(s);
    tiny_con_puts("\r\n");
}

int main()
{
    unsigned int i;
    unsigned int bad_lo = 0;
    unsigned int bad_hi = 0;
    unsigned int v1, v2, v3, v4, v5;
    unsigned int r0, r1, r2, rax;

    /* a) patterns in both areas, read back both */
    for (i = 0; i < 0x780; i++)
        poke(0xB000, i, (i * 3 + 1) & 0xFF);
    for (i = 0x780; i < 0x1000; i++)
        poke(0xB000, i, (i * 7 + 5) & 0xFF);
    for (i = 0; i < 0x780; i++)
        if (peek(0xB000, i) != ((i * 3 + 1) & 0xFF))
            bad_lo++;
    for (i = 0x780; i < 0x1000; i++)
        if (peek(0xB000, i) != ((i * 7 + 5) & 0xFF))
            bad_hi++;

    /* b) mirror probing */
    poke(0xB000, 0, 0x11);
    v1 = peek(0xB000, 0x1000);
    v2 = peek(0xB800, 0);
    poke(0xB000, 0x1000, 0x22);
    v3 = peek(0xB000, 0);
    poke(0xB800, 0, 0x44);
    v4 = peek(0xB000, 0);
    poke(0xB000, 0x780, 0x55);
    v5 = peek(0xB000, 0x1780);

    /* d) refresh state */
    rax = get_refresh_ax();
    r0 = get_refresh();
    set_refresh(0, 0);
    r1 = get_refresh();
    set_refresh(r0 >> 8, r0 & 0xFF);
    r2 = get_refresh();

    /* c) LCD shows only 0000-077F after Fn 12h */
    pofo_gfx_mode(1);
    pofo_gfx_clear(0xFFFF);
    for (i = 0x780; i < 0x1000; i++)
        poke(0xB000, i, 0);
    wait_key();             /* LCD must still be blank */
    rom_refresh();
    wait_key();
    pofo_gfx_mode(0);
    pofo_clear_screen();

    tiny_fmt(buf, "a bad lo=%u hi=%u", bad_lo, bad_hi);
    out(buf);
    tiny_fmt(buf, "b %x %x %x %x %x", v1, v2, v3, v4, v5);
    out(buf);
    tiny_fmt(buf, "d %x %x %x ax=%x", r0, r1, r2, rax);
    out(buf);
    tiny_fmt(buf, "pass=%d fail=%d", (bad_lo | bad_hi) == 0, (bad_lo | bad_hi) != 0);
    out(buf);
    return 0;
}
