/* SPDX-License-Identifier: MIT */
/* Graphics reference test. Runs without entering graphics mode: the
   front copy (B000:0000) and the back buffer (0780h) are compared as
   memory, the results are printed afterwards:
     "GREF refs=<comparisons>" then "pass=<n> fail=<n>", and before
     them "failed: ..." with the first failing cases.
   Parts:
     1. table: single operations against expected bytes and the number
        of changed bytes, on both targets (back target must leave the
        front copy untouched)
     2. font validation
     3. clip: every draw operation clipped into the front copy against
        the same operation unclipped into the back buffer
     4. text, bitmap, shapes: library against a per-pixel reference
        drawn with pofo_gfx_pixel (CLR / SET only, the pattern is
        evaluated here) on the back buffer, for every clip rectangle and
        every mode (CLR SET XOR PAT COPY and an invalid one)
   Failure tags: t<clip>.<x,y pair>.<string>.<mode>, b<clip*10+size>.
   <pos>.<mask>.<mode>, s<clip>.<op>.<shape>.<mode>, c<clip>.<draw>,
   then @<byte offset>:<got>/<expected>. */
#include "pofo_screen.h"
#include "pofo_gfx.h"
#include "tiny.h"
#include "pofo_pff.h"

#define CLR POFO_GFX_CLR
#define SET POFO_GFX_SET
#define XOR POFO_GFX_XOR
#define PATM POFO_GFX_PAT
#define COPY POFO_GFX_COPY

/* ops */
#define P 0   /* pixel(x, y, mode) */
#define H 1   /* hline(x, y, w, mode) */
#define V 2   /* vline(x, y, h, mode) */
#define F 3   /* fill(x, y, w, h, mode) */
#define R 4   /* rect(x, y, w, h, mode) */

/* op, x, y, w, h, mode, init byte, check offset, expected byte, number of
   bytes differing from init in the whole buffer (w = h = 0 for P). */
static int tab[] = {
    P,   0,  0, 0, 0, SET, 0x00,    0, 0x80, 1,
    P,   7,  0, 0, 0, SET, 0x00,    0, 0x01, 1,
    P,   8,  0, 0, 0, SET, 0x00,    1, 0x80, 1,
    P, 232,  0, 0, 0, SET, 0x00,   29, 0x80, 1,
    P, 239,  0, 0, 0, SET, 0x00,   29, 0x01, 1,
    P, 239, 63, 0, 0, SET, 0x00, 1919, 0x01, 1,
    P, 240,  0, 0, 0, SET, 0x00,   29, 0x00, 0,
    P,  -1,  0, 0, 0, SET, 0x00,    0, 0x00, 0,
    P,   0, 64, 0, 0, SET, 0x00,    0, 0x00, 0,
    P,   0, -1, 0, 0, SET, 0x00,    0, 0x00, 0,
    P,   0,  0, 0, 0, CLR, 0xFF,    0, 0x7F, 1,
    P,   3,  0, 0, 0, XOR, 0xFF,    0, 0xEF, 1,
    H,   0,  0,   1, 0, SET, 0x00,    0, 0x80, 1,
    H,   0,  0,   8, 0, SET, 0x00,    0, 0xFF, 1,
    H,   0,  0,   9, 0, SET, 0x00,    1, 0x80, 2,
    H,   7,  0,   1, 0, SET, 0x00,    0, 0x01, 1,
    H,   7,  0,   2, 0, SET, 0x00,    1, 0x80, 2,
    H,   8,  0,   8, 0, SET, 0x00,    1, 0xFF, 1,
    H,   1,  0,   6, 0, SET, 0x00,    0, 0x7E, 1,
    H, 232,  0,   8, 0, SET, 0x00,   29, 0xFF, 1,
    H, 231,  0,   9, 0, SET, 0x00,   28, 0x01, 2,
    H,   0,  0, 240, 0, SET, 0x00,   15, 0xFF, 30,
    H,   0,  0, 300, 0, SET, 0x00,   29, 0xFF, 30,
    H,  -5,  0,  10, 0, SET, 0x00,    0, 0xF8, 1,
    H, 235,  0,  20, 0, SET, 0x00,   29, 0x1F, 1,
    H, 240,  0,   5, 0, SET, 0x00,   29, 0x00, 0,
    H,  10,  0,   0, 0, SET, 0x00,    1, 0x00, 0,
    H,   3,  0,  19, 0, SET, 0x00,    2, 0xFC, 3,
    H,   3,  0,  19, 0, SET, 0x00,    0, 0x1F, 3,
    H,   0,  0,   8, 0, CLR, 0xFF,    0, 0x00, 1,
    H,   5,  0,  14, 0, CLR, 0xFF,    1, 0x00, 3,
    H,   5,  0,  14, 0, CLR, 0xFF,    0, 0xF8, 3,
    H,   0,  0,  16, 0, XOR, 0xAA,    1, 0x55, 2,
    H,   4,  0,  12, 0, XOR, 0xFF,    0, 0xF0, 2,
    V,   0,  0,   0, 64, SET, 0x00, 1890, 0x80, 64,
    V, 239,  0,   0, 70, SET, 0x00, 1919, 0x01, 64,
    V,  10, -3,   0,  5, SET, 0x00,   31, 0x20, 2,
    V,  10,  5,   0,  0, SET, 0x00,  151, 0x00, 0,
    F,   0,  0,   8,  2, SET, 0x00,   30, 0xFF, 2,
    F,   7,  1,   2,  3, SET, 0x00,   30, 0x01, 6,
    F,   7,  1,   2,  3, SET, 0x00,   61, 0x80, 6,
    F,  -4, -4,   8,  8, SET, 0x00,   90, 0xF0, 4,
    F,  -4, -4,   8,  8, SET, 0x00,  120, 0x00, 4,
    F, 236, 60,  10, 10, SET, 0x00, 1829, 0x0F, 4,
    F, 236, 60,  10, 10, SET, 0x00, 1919, 0x0F, 4,
    F,   0,  0, 240, 64, SET, 0x00, 1000, 0xFF, 1920,
    F,   0,  0, 240, 64, CLR, 0xFF, 1000, 0x00, 1920,
    F,   0,  0, 240, 64, XOR, 0x55, 1919, 0xAA, 1920,
    F,   5,  3,   0,  5, SET, 0x00,   90, 0x00, 0,
    F,   5,  3,   5,  0, SET, 0x00,   90, 0x00, 0,
    F, 300,  3,   5,  5, SET, 0x00,   90, 0x00, 0,
    F,   5, 70,   5,  5, SET, 0x00,   90, 0x00, 0,
    F,  16,  2,  40,  2, XOR, 0x0F,   62, 0xF0, 10,
    F,  16,  2,  40,  2, XOR, 0x0F,   64, 0xF0, 10,
    F,  20,  0,   3,  1, CLR, 0xFF,    2, 0xF1, 1,
    R,   0,  0,   8,  3, SET, 0x00,   30, 0x81, 3,
    R,   0,  0,   8,  3, SET, 0x00,   60, 0xFF, 3,
    R,   0,  0,   1,  1, SET, 0x00,    0, 0x80, 1,
    R,   0,  0,   2,  2, SET, 0x00,   30, 0xC0, 2,
    R,   4,  4,  10,  5, SET, 0x00,  150, 0x08, 10,
    R,   4,  4,  10,  5, SET, 0x00,  151, 0x04, 10
};
#define N (sizeof(tab) / sizeof(int) / 10)

/* Clip rectangles x0, y0, x1, y1 (inclusive) */
static int clips[] = {
    0, 0, 239, 63,       /* whole screen */
    8, 8, 15, 15,       /* exactly one byte */
    5, 3, 18, 40,       /* unaligned both sides */
    7, 0, 8, 63,        /* two bytes, one pixel each */
    100, 20, 99, 30,    /* empty (x0 > x1) */
    300, 0, 310, 10,    /* fully outside */
    -5, -5, 3, 3,       /* partly outside top left */
    239, 63, 239, 63,   /* last pixel */
    16, 0, 47, 63,      /* byte aligned run */
    30, 60, 300, 90     /* partly outside bottom right */
};
#define NCLIP (sizeof(clips) / sizeof(int) / 4)

/* Modes of the reference tests: the five modes and an invalid one (which
   behaves as COPY). */
static int modes[] = { CLR, SET, XOR, PATM, COPY, 9 };
#define NMODE 6

/* pattern of every PAT drawing in the reference tests */
#define PATV 0x2288

/* screen contents outside the drawing: even rows 6Dh, odd rows 93h */
#define BG 0x936D

static unsigned int pass;
static unsigned int fail;
static unsigned int nref;
static char first[100];
static char *fp = first;

static unsigned char ba[1920];
static unsigned char bb[1920];

/* B000:offset */
static unsigned int peek(off)
unsigned int off;
{
#asm
#if __FIRST_ARG_IN_AX__
    mov bx,ax
#else
    mov bx,sp
    mov bx,2[bx]
#endif
    mov ax,#$B000
    mov es,ax
    seg es
    mov al,[bx]
    xor ah,ah
#endasm
}

/* Copies the 1920 bytes at B000:off to dst. */
static void vcopy(dst, off)
unsigned char *dst;
unsigned int off;
{
#asm
    mov bx,sp
#if !__CALLER_SAVES__
    push si
    push di
#endif
#if __FIRST_ARG_IN_AX__
    mov di,ax
    mov si,2[bx]
#else
    mov di,2[bx]
    mov si,4[bx]
#endif
    push ds
    pop es
    mov ax,#$B000
    mov ds,ax
    mov cx,#960
    cld
    rep
    movsw
    push es
    pop ds
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
#endasm
}

/* Number of the 1920 bytes at B000:base different from b. */
static unsigned int count_not(b, base)
unsigned int b;
unsigned int base;
{
#asm
    mov bx,sp
#if !__CALLER_SAVES__
    push di
#endif
#if __FIRST_ARG_IN_AX__
    mov dx,ax
    mov di,2[bx]
#else
    mov dx,2[bx]
    mov di,4[bx]
#endif
    mov ax,#$B000
    mov es,ax
    xor bx,bx
    mov cx,#1920
    cld
.cn_l:
    seg es
    mov al,[di]
    inc di
    cmp al,dl
    je .cn_eq
    inc bx
.cn_eq:
    loop .cn_l
    mov ax,bx
#if !__CALLER_SAVES__
    pop di
#endif
#endasm
}

/* Index of the first byte where ba and bb differ, -1 if equal. */
static int diff()
{
    int i;

    for (i = 0; i < 1920; i++)
        if (ba[i] != bb[i])
            return i;
    return -1;
}

/* Starts drawing on the back buffer (t = 1) or the front copy (t = 0)
   with the clip c, background BG. */
static void begin(t, c)
int t;
int *c;
{
    pofo_gfx_target(t ? POFO_GFX_BACK : POFO_GFX_FRONT);
    pofo_gfx_clear(BG);
    pofo_gfx_clip(c[0], c[1], c[2], c[3]);
}

/* Compares the front copy (library) with the back buffer (reference) and
   counts the result; tag/a/b/c/d identify the case in the failure list. */
static int compare(tag, a, b, c, d)
char *tag;
int a;
int b;
int c;
int d;
{
    int i;

    pofo_gfx_clip(0, 0, 239, 63);
    pofo_gfx_target(POFO_GFX_FRONT);
    vcopy(ba, 0);
    vcopy(bb, POFO_GFX_BACK);
    nref++;
    i = diff();
    if (i < 0) {
        pass++;
        return 1;
    }
    fail++;
    if (fp - first < 70)
        fp = tiny_fmt(fp, "%s%d.%d.%d.%d@%d:%x/%x ", tag, a, b, c, d, i,
                      ba[i], bb[i]);
    return 0;
}

/* Reference pixel: source pixel `on` drawn with mode md using only
   CLR / SET pixels (the pattern is evaluated here). COPY and above write
   the light pixel as well. */
static void rpx(x, y, on, md)
int x;
int y;
int on;
int md;
{
    unsigned int r;

    if (md >= COPY) {
        pofo_gfx_pixel(x, y, on ? SET : CLR);
    } else if (!on) {
        return;
    } else if (md == PATM) {
        r = ((y & 1) ? (PATV >> 8) : PATV) & 0xFF;
        pofo_gfx_pixel(x, y, (r & (0x80 >> (x & 7))) ? SET : CLR);
    } else {
        pofo_gfx_pixel(x, y, md);
    }
}

static void draw(k)
int k;
{
    switch (k) {
    case 0: pofo_gfx_fill(3, 2, 40, 30, SET); break;
    case 1: pofo_gfx_fill(0, 0, 240, 64, XOR); break;
    case 2: pofo_gfx_fill(-4, 10, 300, 30, CLR); break;
    case 3: pofo_gfx_rect(2, 2, 60, 40, SET); break;
    case 4: pofo_gfx_hline(-10, 5, 300, XOR); break;
    case 5: pofo_gfx_vline(9, -3, 80, SET); break;
    case 6: pofo_gfx_pixel(8, 8, SET); break;
    case 7: pofo_gfx_text(1, 1, "AB gj", SET); break;
    case 8: pofo_gfx_text(-4, 20, "Hello, World", XOR); break;
    case 9: pofo_gfx_text(200, 55, "Tail gy", CLR); break;
    case 10: pofo_gfx_fill(5, 5, 200, 50, PATM); break;
    case 11: pofo_gfx_fill(13, 3, 34, 58, PATM); break;
    case 12: pofo_gfx_fill(5, 5, 200, 50, COPY); break;
    case 13: pofo_gfx_fill(13, 3, 34, 58, 9); break;
    case 14: pofo_gfx_rect(2, 2, 60, 40, PATM); break;
    case 15: pofo_gfx_hline(-10, 5, 300, PATM); break;
    case 16: pofo_gfx_vline(9, -3, 80, PATM); break;
    case 17: pofo_gfx_text(200, 55, "Tail gy", PATM); break;
    case 18: pofo_gfx_text(-4, 20, "Hello, World", COPY); break;
    case 19: pofo_gfx_text(1, 1, "AB gj", 9); break;
    }
}
#define NDRAW 20

int main()
{
    int i;
    int t;
    int *c;
    unsigned int got;
    unsigned int cnt;
    char buf[32];

    /* part 1: direct (front copy); then the back buffer with the front
       area 0000-077F filled with 0x5A, which must stay untouched */
    for (i = 0; i < 2 * N; i++) {
        t = i >= N;
        c = tab + (t ? i - N : i) * 10;
        if (t) {
            pofo_gfx_target(POFO_GFX_FRONT);
            pofo_gfx_clear(0x5A5A);
            pofo_gfx_target(POFO_GFX_BACK);
        }
        pofo_gfx_clear(c[6] * 0x101);
        switch (c[0]) {
        case P: pofo_gfx_pixel(c[1], c[2], c[5]); break;
        case H: pofo_gfx_hline(c[1], c[2], c[3], c[5]); break;
        case V: pofo_gfx_vline(c[1], c[2], c[4], c[5]); break;
        case F: pofo_gfx_fill(c[1], c[2], c[3], c[4], c[5]); break;
        case R: pofo_gfx_rect(c[1], c[2], c[3], c[4], c[5]); break;
        }
        got = peek(c[7] + (t ? POFO_GFX_BACK : 0));
        cnt = count_not(c[6], t ? POFO_GFX_BACK : 0);
        nref++;
        if (got == (unsigned)c[8] && cnt == (unsigned)c[9] &&
            (!t || count_not(0x5A, 0) == 0)) {
            pass++;
        } else {
            fail++;
            if (fp - first < 70)
                fp = tiny_fmt(fp, "T%d ", i);
        }
    }
    pofo_gfx_target(POFO_GFX_FRONT);

    /* part 2: font validation, width, pitch, glyph blit ('A' at x = 0, 16) */
    {
        static unsigned char bad[32];
        unsigned char *g = pofo_pff_6x9 + pofo_pff_6x9[4] +
                           ('A' - pofo_pff_6x9[7]) * pofo_pff_6x9[6];
        int ok = 1;

        tiny_mem_copy(bad, pofo_pff_6x9, 32);
        ok &= pofo_gfx_font(pofo_pff_6x9) == 0;
        bad[3] = '2';
        ok &= pofo_gfx_font(bad) != 0;
        bad[3] = '1';
        bad[9] = 0;
        ok &= pofo_gfx_font(bad) != 0;
        bad[9] = 1;
        bad[5] = 9;
        ok &= pofo_gfx_font(bad) != 0;
        ok &= pofo_gfx_text_width("abc") == 18;
        ok &= pofo_gfx_line_pitch() == 9;
        pofo_gfx_clear(0);
        pofo_gfx_text(0, 0, "A", SET);
        pofo_gfx_text(16, 0, "A", SET);
        for (i = 0; i < 9; i++) {
            ok &= peek(i * 30) == g[i];
            ok &= peek(i * 30 + 2) == g[i];
        }
        nref++;
        if (ok) pass++; else { fail++; fp = tiny_str_copy(fp, "FONT "); }
    }

    /* part 3: clip, every clip x draw operation: clipped into the front
       copy against unclipped into the back buffer, masked by the clip */
    {
        static unsigned char cm[30];
        unsigned char *fq;
        unsigned char *rq;
        int ci;
        int k;
        int col;
        int row;
        int bit;
        int m;
        int ok;
        unsigned int in;

        for (ci = 0; ci < NCLIP; ci++) {
            c = clips + ci * 4;
            for (col = 0; col < 30; col++) {
                cm[col] = 0;
                for (bit = 0; bit < 8; bit++)
                    if (col * 8 + bit >= c[0] && col * 8 + bit <= c[2])
                        cm[col] |= 0x80 >> bit;
            }
            for (k = 0; k < NDRAW; k++) {
                pofo_gfx_pattern(PATV);
                pofo_gfx_clip(0, 0, 239, 63);
                pofo_gfx_target(POFO_GFX_BACK);
                pofo_gfx_clear(BG);
                draw(k);
                pofo_gfx_target(POFO_GFX_FRONT);
                pofo_gfx_clear(BG);
                pofo_gfx_clip(c[0], c[1], c[2], c[3]);
                draw(k);
                pofo_gfx_clip(0, 0, 239, 63);
                vcopy(ba, 0);
                vcopy(bb, POFO_GFX_BACK);
                ok = 1;
                fq = ba;
                rq = bb;
                for (row = 0; row < 64 && ok; row++) {
                    in = (row & 1) ? 0x93 : 0x6D;
                    for (col = 0; col < 30; col++, fq++, rq++) {
                        m = (row >= c[1] && row <= c[3]) ? cm[col] : 0;
                        if (*fq != (unsigned char)((*rq & m) | (in & ~m))) {
                            ok = 0;
                            break;
                        }
                    }
                }
                nref++;
                if (ok) pass++;
                else {
                    fail++;
                    if (fp - first < 70)
                        fp = tiny_fmt(fp, "c%d.%d ", ci, k);
                }
            }
        }
        /* one byte clip, everything set -> exactly one byte */
        pofo_gfx_clear(0);
        pofo_gfx_clip(8, 8, 15, 15);
        pofo_gfx_fill(0, 0, 240, 64, SET);
        pofo_gfx_clip(0, 0, 239, 63);
        ok = peek(8 * 30 + 1) == 0xFF && peek(15 * 30 + 1) == 0xFF &&
             peek(7 * 30 + 1) == 0 && peek(16 * 30 + 1) == 0 &&
             peek(8 * 30) == 0 && peek(8 * 30 + 2) == 0 &&
             count_not(0, 0) == 8;
        nref++;
        if (ok) pass++; else { fail++; fp = tiny_str_copy(fp, "E1 "); }
        /* PAT over the whole screen equals clear(pattern) */
        pofo_gfx_target(POFO_GFX_BACK);
        pofo_gfx_clear(0x1FE3);
        pofo_gfx_target(POFO_GFX_FRONT);
        pofo_gfx_pattern(0x1FE3);
        pofo_gfx_fill(0, 0, 240, 64, PATM);
        vcopy(ba, 0);
        vcopy(bb, POFO_GFX_BACK);
        nref++;
        if (diff() < 0) pass++; else { fail++; fp = tiny_str_copy(fp, "E2 "); }
    }

    /* part 4a: text against the reference: positions around every edge,
       strings with codes outside the font, every mode, every clip */
    {
        static char *ts[] = { "AB gj", "Hello, World", "W", "\001\377x~", "" };
        static int tp[] = { 1, 1,  -4, 20,  200, 55,  -13, 30,
                            -6, -3,  235, 60,  233, 0,  3, 59,
                            7, 62,  239, 10,  -30, 10,  240, 10,
                            100, -9,  100, -8,  100, 63,  100, 64 };
        unsigned char *gf;
        int ci;
        int tj;
        int ti;
        int mi;
        int col;
        int row;
        int x;
        int y;
        int cw;
        int on;
        char *sp;
        unsigned int code;

        gf = pofo_pff_6x9;
        cw = gf[5];
        pofo_gfx_font(pofo_pff_6x9);
        pofo_gfx_pattern(PATV);
        for (ci = 0; ci < NCLIP; ci++) {
            c = clips + ci * 4;
            for (tj = 0; tj < 16; tj++) {
                for (ti = 0; ti < 5; ti++) {
                    for (mi = 0; mi < NMODE; mi++) {
                        x = tp[tj * 2];
                        y = tp[tj * 2 + 1];
                        begin(1, c);
                        for (sp = ts[ti]; *sp; sp++, x += cw) {
                            code = (unsigned char)*sp;
                            if (code < gf[7] || code > gf[8])
                                code = '?';
                            for (row = 0; row < gf[6]; row++)
                                for (col = 0; col < cw; col++) {
                                    on = (gf[gf[4] + (code - gf[7]) * gf[6] +
                                             row] & (0x80 >> col)) != 0;
                                    if (on || modes[mi] >= COPY)
                                        rpx(x + col, y + row, on, modes[mi]);
                                }
                        }
                        begin(0, c);
                        pofo_gfx_text(tp[tj * 2], y, ts[ti], modes[mi]);
                        compare("t", ci, tj, ti, modes[mi]);
                    }
                }
            }
        }
    }

    /* part 4b: bitmap against the reference: sizes around byte
       boundaries, positions around every edge, with and without mask,
       every mode, every clip */
    {
        static unsigned char bd[64];
        static unsigned char bmk[64];
        static int bs[] = { 8, 8,  16, 16,  5, 3,  12, 9,  1, 4,  9, 2,  24, 5 };
        static int bp[] = { 0, 0,  -9, 5,  3, -2,  7, 60,  13, 30,  230, 20,
                            233, 62,  -3, -3,  235, 0,  120, 63 };
        int ci;
        int si;
        int pj;
        int mk;
        int mi;
        int bw;
        int bh;
        int bpr;
        int col;
        int row;
        int x;
        int y;
        int on;

        for (i = 0; i < 64; i++) {
            bd[i] = (i * 37 + 11) & 0xFF;
            bmk[i] = ((i * 91 + 5) ^ (i << 3)) & 0xFF;
        }
        pofo_gfx_pattern(PATV);
        for (ci = 0; ci < NCLIP; ci++) {
            c = clips + ci * 4;
            for (si = 0; si < 7; si++) {
                bw = bs[si * 2];
                bh = bs[si * 2 + 1];
                bpr = (bw + 7) >> 3;
                for (pj = 0; pj < 10; pj++) {
                    for (mk = 0; mk < 2; mk++) {
                        for (mi = 0; mi < NMODE; mi++) {
                            x = bp[pj * 2];
                            y = bp[pj * 2 + 1];
                            begin(1, c);
                            for (row = 0; row < bh; row++)
                                for (col = 0; col < bw; col++) {
                                    if (mk && !(bmk[row * bpr + (col >> 3)] &
                                                (0x80 >> (col & 7))))
                                        continue;
                                    on = (bd[row * bpr + (col >> 3)] &
                                          (0x80 >> (col & 7))) != 0;
                                    if (on || modes[mi] >= COPY)
                                        rpx(x + col, y + row, on, modes[mi]);
                                }
                            begin(0, c);
                            pofo_gfx_bitmap(x, y, bw, bh, bd, mk ? bmk : 0,
                                            modes[mi]);
                            compare("b", ci * 10 + si, pj, mk, modes[mi]);
                        }
                    }
                }
            }
        }
    }

    /* part 4c: pixel / hline / vline / fill / rect in every mode against
       the reference, every clip */
    {
        static int sh[] = { 3, 2, 13, 7,  -4, 10, 30, 5,  230, 58, 20, 10,
                            8, 8, 8, 8,  5, 3, 1, 1,  100, 20, 70, 3 };
        int ci;
        int op;
        int s;
        int mi;
        int x;
        int y;
        int w;
        int h;
        int col;
        int row;
        int md;

        pofo_gfx_pattern(PATV);
        for (ci = 0; ci < NCLIP; ci++) {
            c = clips + ci * 4;
            for (op = P; op <= R; op++) {
                for (s = 0; s < 6; s++) {
                    x = sh[s * 4];
                    y = sh[s * 4 + 1];
                    w = sh[s * 4 + 2];
                    h = sh[s * 4 + 3];
                    for (mi = 0; mi < NMODE; mi++) {
                        md = modes[mi];
                        begin(1, c);
                        switch (op) {
                        case P: rpx(x, y, 1, md); break;
                        case H:
                            for (col = 0; col < w; col++)
                                rpx(x + col, y, 1, md);
                            break;
                        case V:
                            for (row = 0; row < h; row++)
                                rpx(x, y + row, 1, md);
                            break;
                        case F:
                            for (row = 0; row < h; row++)
                                for (col = 0; col < w; col++)
                                    rpx(x + col, y + row, 1, md);
                            break;
                        case R:
                            for (row = 0; row < h; row++)
                                for (col = 0; col < w; col++)
                                    if (row == 0 || row == h - 1 ||
                                        col == 0 || col == w - 1)
                                        rpx(x + col, y + row, 1, md);
                            break;
                        }
                        begin(0, c);
                        switch (op) {
                        case P: pofo_gfx_pixel(x, y, md); break;
                        case H: pofo_gfx_hline(x, y, w, md); break;
                        case V: pofo_gfx_vline(x, y, h, md); break;
                        case F: pofo_gfx_fill(x, y, w, h, md); break;
                        case R: pofo_gfx_rect(x, y, w, h, md); break;
                        }
                        compare("s", ci, op, s, md);
                    }
                }
            }
        }
    }

    pofo_screen_clear();
    tiny_fmt(buf, "GREF refs=%u\r\n", nref);
    tiny_con_puts(buf);
    if (first[0]) {
        tiny_con_puts("failed: ");
        tiny_con_puts(first);
        tiny_con_puts("\r\n");
    }
    tiny_fmt(buf, "pass=%u fail=%u\r\n", pass, fail);
    tiny_con_puts(buf);
    return 0;
}
