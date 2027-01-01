/* SPDX-License-Identifier: MIT */
/* event test, text mode: the program stays in text mode 7 and waits in
   INT 16h; the host starts a ROM application (Atari+S), which restores the
   text screen itself. The handler must never be called. 'q' ends with one
   line "EVTEXT events <n> done <rc>". */
#include "t_util.h"
#include "pofo_event.h"

unsigned int events, rc;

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

static int on_event(ev)
pofo_event_t *ev;
{
    events++;
    return 0;
}

static void run()
{
    unsigned int k;

#asm
    mov ax,#7
    int $10
#endasm
    pofo_event_init(POFO_EV_SCREEN_MODE, on_event);
    tiny_con_puts("EVTEXT READY\r\n");
    do {
        k = t_getkey() & 0xFF;
    } while (k != 'q');
    rc = pofo_event_done(POFO_EV_SCREEN_MODE);
    tiny_fmt(t_line, "EVTEXT events %u done %u\r\n", events, rc);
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
