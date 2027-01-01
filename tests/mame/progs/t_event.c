/* SPDX-License-Identifier: MIT */
/* event test: graphics mode 4, picture, pofo_event hook. While the loop
   waits in INT 16h the host starts a ROM application (Atari+S); when the
   ROM restores mode 4 the handler repaints the picture plus a filled box
   at once. 'q' ends: text mode, then one line
   "EVENT <bios mode in mode 4> done <rc> events <n> <ev->code>". */
#include "t_util.h"
#include "pofo_gfx.h"
#include "pofo_event.h"

unsigned int events, last_ev, rc, bmode;

/* Own 1.5 KB stack inside the image, then DOS gives back everything
   above the image (ROM applications need free RAM; a .COM owns it all).
   Returns on the new stack, so the caller's frame is left behind and the
   caller must never return. */
char t_stk[1536];

#asm
    .text
    export _t_shrink
_t_shrink:
    pop ax
    mov sp,#_t_stk+1536
    push ax
    mov ax,ds
    mov bx,cs
    sub ax,bx
    mov bx,#__end+15
    mov cl,#4
    shr bx,cl
    add bx,ax
    push cs
    pop es
    mov ah,#$4A
    int $21
    push ds
    pop es
    ret
#endasm

static unsigned int bios_mode()
{
#asm
    push ds
    mov ax,#$40
    mov ds,ax
    mov al,[$49]
    xor ah,ah
    pop ds
#endasm
}

static void paint(mark)
int mark;
{
    pofo_gfx_clear(0);
    pofo_gfx_rect(0, 0, 240, 64, POFO_GFX_SET);
    pofo_gfx_hline(0, 32, 240, POFO_GFX_SET);
    pofo_gfx_vline(60, 0, 64, POFO_GFX_SET);
    pofo_gfx_fill(10, 10, 20, 8, POFO_GFX_SET);
    if (mark)
        pofo_gfx_fill(120, 40, 24, 16, POFO_GFX_SET);
    pofo_gfx_flush(0, 63);
}

static int on_event(ev)
pofo_event_t *ev;
{
    events++;
    last_ev = ev->code;
    paint(1);
    return 0;
}

static void run()
{
    unsigned int k;

    pofo_gfx_mode(1);
    bmode = bios_mode();
    pofo_event_init(POFO_EV_SCREEN_MODE, on_event);
    paint(0);
    do {
        k = t_getkey() & 0xFF;
    } while (k != 'q');
    pofo_gfx_mode(0);
    pofo_clear_screen();
    rc = pofo_event_done(POFO_EV_SCREEN_MODE);
    tiny_fmt(t_line, "EVENT %u done %u events %u %u\r\n", bmode, rc, events,
             last_ev);
    tiny_con_puts(t_line);
#asm
    mov ax,#$4C00
    int $21
#endasm
}

extern void t_shrink();

int main()
{
    t_shrink();
    run();
    return 0;
}
