/* pofo_sound: after a key each, times (markers at B000:0F00) a beep,
   a 100 x 10 ms tone and dial("123"); then for each setting what = 0..4
   prints "S<what> <initial> <set ret> <query> <restore ret> <query>"
   (set value = initial ^ 1). */
#include "t_util.h"
#include "pofo_sound.h"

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

int main()
{
    int w, a, b, c, d, e;

    t_getkey();
    mk_val = 1; mark();
    pofo_sound_effect(POFO_SOUND_EFFECT_BEEP);
    mk_val = 2; mark();
    t_getkey();
    mk_val = 3; mark();
    pofo_sound_tone(0x30, 100);
    mk_val = 4; mark();
    t_getkey();
    mk_val = 5; mark();
    pofo_sound_dial("123");
    mk_val = 6; mark();
    for (w = POFO_SOUND_STATE_MUTE; w <= POFO_SOUND_STATE_DTMF; w++) {
        a = pofo_sound_state(w, POFO_QUERY);
        b = pofo_sound_state(w, a ^ 1);
        c = pofo_sound_state(w, POFO_QUERY);
        d = pofo_sound_state(w, a);
        e = pofo_sound_state(w, POFO_QUERY);
        tiny_fmt(t_line, "S%d %d %d %d %d %d\r\n", w, a, b, c, d, e);
        tiny_con_puts(t_line);
    }
    return 0;
}
