#ifndef POFO_SOUND_H
#define POFO_SOUND_H

#include "pofo.h"

/* pofo_sound_effect(what): INT 61h Fn 15h, a built-in sound. what is
   POFO_SOUND_EFFECT_CLICK, POFO_SOUND_EFFECT_BEEP or
   POFO_SOUND_EFFECT_ALARM. Blocks until the sound ends (MAME: beep 250 ms). The same holds for tone and
   dial. */
#define POFO_SOUND_EFFECT_CLICK 0
#define POFO_SOUND_EFFECT_BEEP  1
#define POFO_SOUND_EFFECT_ALARM 2
void pofo_sound_effect();

/* pofo_sound_tone(code, len10ms): INT 61h Fn 16h, one melody tone.
   code is a PCD3311T 6-bit tone code (docs/INT61H.md lists D#5..D#7,
   622.3..2489.0 Hz), len10ms the length in units of 10 ms. */
void pofo_sound_tone();

/* pofo_sound_dial(digits): INT 61h Fn 17h, DTMF tones for a
   zero-terminated string of 0-9 A-D * # (upper case). */
void pofo_sound_dial();

/* pofo_sound_state(what, state): INT 61h Fn 18h, sound settings. what
   is one of the POFO_SOUND_STATE_* below; state POFO_QUERY (-1) = query
   only, else set.
   Returns the previous value. For 0..3: 1 = on, 0 = off (set 0 = off,
   1 = on). POFO_SOUND_STATE_DTMF is the tone duration as a busy-wait loop
   count (16 bit, default 0x72E3 = 29411, 0 = 65536); as POFO_QUERY (-1)
   means query, only 0..32767 can be set. See docs/INT61H.md. */
#define POFO_SOUND_STATE_MUTE   0
#define POFO_SOUND_STATE_KCLICK 1  /* key click */
#define POFO_SOUND_STATE_BLEEP  2
#define POFO_SOUND_STATE_ALARM  3
#define POFO_SOUND_STATE_DTMF   4  /* DTMF duration */
int pofo_sound_state();

#endif
