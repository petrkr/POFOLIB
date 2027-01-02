#ifndef POFO_SOUND_H
#define POFO_SOUND_H

#include "pofo.h"

/* pofo_sound_effect(what): INT 61h/15h built-in sound. Blocks until it ends
   (as do tone and dial). */
#define POFO_SOUND_EFFECT_CLICK 0
#define POFO_SOUND_EFFECT_BEEP  1
#define POFO_SOUND_EFFECT_ALARM 2
void pofo_sound_effect();

/* pofo_sound_tone(code, len10ms): INT 61h/16h; code = PCD3311T 6-bit tone
   code (table in docs/INT61H.md), length in 10 ms units. */
void pofo_sound_tone();

/* pofo_sound_dial(digits): INT 61h/17h, DTMF tones for a string of
   0-9 A-D * # (upper case). */
void pofo_sound_dial();

/* pofo_sound_state(what, state): INT 61h/18h settings; state POFO_QUERY =
   get, else set; returns the previous value. what 0..3: 1 on, 0 off. DTMF:
   duration as busy-wait loop count (default 0x72E3, 0 = 65536); only
   0..32767 can be set. */
#define POFO_SOUND_STATE_MUTE   0
#define POFO_SOUND_STATE_KCLICK 1  /* key click */
#define POFO_SOUND_STATE_BLEEP  2
#define POFO_SOUND_STATE_ALARM  3
#define POFO_SOUND_STATE_DTMF   4  /* DTMF duration */
int pofo_sound_state();

#endif
