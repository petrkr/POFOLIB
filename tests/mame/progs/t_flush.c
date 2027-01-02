/* SPDX-License-Identifier: MIT */
/* Flush variants of the full-screen LCD update, 300 flushes each, with
   the image checkable on the LCD after every variant. Each variant draws
   the same image plus a marker bar on row 61 whose width (4 * (variant +
   1) pixels from x = 2) identifies the variant.
   A: per row address, per byte 0Ch + data, shift-sequence bit reverse,
      CLI/STI per command+data pair.
   B: as A, 256 B table + XLAT reverse, CLI/STI once per row.
   C: address once, 0Ch once, then 1920 data writes (assumes the
      controller repeats the last instruction), table reverse.
   D: as C without the reverse (mirrored image).
   E: pofo_gfx_flush (per row: address + 0Ch once, 30 data writes, table).
   F: diff flush (back buffer at POFO_GFX_BACK, front copy at
      POFO_GFX_FRONT), timed for (1) nothing changed, (2) one 8x8 area
      toggled per flush, (3) the whole screen toggled per flush (the
      toggling draw is included).
   Before each variant the program waits for a key (image already
   prepared), writes marker 2*v+1 to B000:0F00, runs FLUSH_N flushes,
   writes marker 2*v+2 there and waits for a second key so the LCD can be
   inspected. The test times the loop from the two marker writes. */
#include "pofo_screen.h"
#include "pofo_gfx.h"
#include "pofo_pff.h"

unsigned char fb_rev[256];
#define FLUSH_N 20

unsigned char mk_val;

/* write mk_val to B000:0F00 (unused VRAM area) */
static void mark()
{
#asm
    mov al,[_mk_val]
    mov bx,#$B000
    mov es,bx
    seg es
    mov [$0F00],al
    push ds
    pop es
#endasm
}

static void wait_key()
{
#asm
    mov ah,#8
    int $21
#endasm
}

static void flush_a()
{
#asm
#if !__CALLER_SAVES__
    push si
#endif
    mov ax,#$B000
    mov ds,ax
    xor si,si
    mov bx,#64
    cld
.fa_row:
    mov ax,si
    mov ah,#$0A
    call .fa_cmd
    mov ax,si
    mov al,ah
    mov ah,#$0B
    call .fa_cmd
    mov cx,#30
.fa_byte:
    lodsb
    shr al,#1
    rcl ah,#1
    shr al,#1
    rcl ah,#1
    shr al,#1
    rcl ah,#1
    shr al,#1
    rcl ah,#1
    shr al,#1
    rcl ah,#1
    shr al,#1
    rcl ah,#1
    shr al,#1
    rcl ah,#1
    shr al,#1
    rcl ah,#1
    mov al,ah
    mov ah,#$0C
    call .fa_cmd
    loop .fa_byte
    dec bx
    jnz .fa_row
    push ss
    pop ds
#if !__CALLER_SAVES__
    pop si
#endif
    ret
.fa_cmd:
    cli
    push ax
    mov al,ah
    mov dx,#$8011
    out dx,al
    pop ax
    mov dx,#$8010
    out dx,al
    sti
    ret
#endasm
}

static void flush_b()
{
#asm
#if !__CALLER_SAVES__
    push si
    push di
#endif
    mov bx,#_fb_rev
    mov ax,#$B000
    mov es,ax
    xor si,si
    mov di,#64
    cld
.fb_row:
    cli
    mov dx,#$8011
    mov al,#$0A
    out dx,al
    mov ax,si
    mov dx,#$8010
    out dx,al
    mov dx,#$8011
    mov al,#$0B
    out dx,al
    mov ax,si
    mov al,ah
    mov dx,#$8010
    out dx,al
    mov cx,#30
.fb_byte:
    mov dx,#$8011
    mov al,#$0C
    out dx,al
    seg es
    lodsb
    xlat
    mov dx,#$8010
    out dx,al
    loop .fb_byte
    sti
    dec di
    jnz .fb_row
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
#endasm
}

static void flush_c()
{
#asm
#if !__CALLER_SAVES__
    push si
#endif
    mov bx,#_fb_rev
    mov ax,#$B000
    mov es,ax
    xor si,si
    cld
    cli
    mov dx,#$8011
    mov al,#$0A
    out dx,al
    mov dx,#$8010
    xor al,al
    out dx,al
    mov dx,#$8011
    mov al,#$0B
    out dx,al
    mov dx,#$8010
    xor al,al
    out dx,al
    mov dx,#$8011
    mov al,#$0C
    out dx,al
    mov dx,#$8010
    mov cx,#1920
.fc_l:
    seg es
    lodsb
    xlat
    out dx,al
    loop .fc_l
    sti
#if !__CALLER_SAVES__
    pop si
#endif
#endasm
}

static void flush_d()
{
#asm
#if !__CALLER_SAVES__
    push si
#endif
    mov ax,#$B000
    mov es,ax
    xor si,si
    cld
    cli
    mov dx,#$8011
    mov al,#$0A
    out dx,al
    mov dx,#$8010
    xor al,al
    out dx,al
    mov dx,#$8011
    mov al,#$0B
    out dx,al
    mov dx,#$8010
    xor al,al
    out dx,al
    mov dx,#$8011
    mov al,#$0C
    out dx,al
    mov dx,#$8010
    mov cx,#1920
.fd_l:
    seg es
    lodsb
    out dx,al
    loop .fd_l
    sti
#if !__CALLER_SAVES__
    pop si
#endif
#endasm
}

static void image(v)
int v;
{
    pofo_gfx_font(pofo_pff_6x9);
    pofo_gfx_clear(0);
    pofo_gfx_rect(0, 0, 240, 64, POFO_GFX_SET);
    pofo_gfx_fill(10, 10, 60, 20, POFO_GFX_SET);
    pofo_gfx_hline(0, 40, 200, POFO_GFX_SET);
    pofo_gfx_text(8, 44, "FLUSH BENCH 0123", POFO_GFX_SET);
    pofo_gfx_text(110, 12, "Right side", POFO_GFX_SET);
    pofo_gfx_hline(2, 61, 4 * (v + 1), POFO_GFX_SET);
}

int main()
{
    int v;
    int i;
    unsigned int b;
    unsigned int r;

    for (i = 0; i < 256; i++) {
        b = i;
        r = 0;
        for (v = 0; v < 8; v++) {
            r = (r << 1) | (b & 1);
            b >>= 1;
        }
        fb_rev[i] = r;
    }
    pofo_gfx_mode(1);
    image(0);
    for (v = 0; v < 5; v++) {
        pofo_gfx_clear(0);
        flush_a();                 /* blank LCD first */
        image(v);
        wait_key();
        mk_val = v * 2 + 1;
        mark();
        for (i = 0; i < FLUSH_N; i++) {
            switch (v) {
            case 0: flush_a(); break;
            case 1: flush_b(); break;
            case 2: flush_c(); break;
            case 3: flush_d(); break;
            case 4: pofo_gfx_flush(0, 63); break;
            }
        }
        mk_val = v * 2 + 2;
        mark();
        wait_key();
    }
    /* F: diff flush; every variant starts with its image flushed */
    pofo_gfx_target(POFO_GFX_FRONT);
    pofo_gfx_clear(0);
    pofo_gfx_flush(0, 63);
    for (v = 5; v < 8; v++) {
        pofo_gfx_target(POFO_GFX_BACK);
        image(v);
        pofo_gfx_flush(0, 63);
        wait_key();
        mk_val = v * 2 + 1;
        mark();
        for (i = 0; i < FLUSH_N; i++) {
            if (v == 6)
                pofo_gfx_fill(100, 20, 8, 8, POFO_GFX_XOR);
            else if (v == 7)
                pofo_gfx_fill(0, 0, 240, 64, POFO_GFX_XOR);
            pofo_gfx_flush(0, 63);
        }
        mk_val = v * 2 + 2;
        mark();
        wait_key();
    }
    pofo_gfx_target(POFO_GFX_FRONT);
    pofo_gfx_mode(0);
    pofo_screen_clear();
    return 0;
}
