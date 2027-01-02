#ifndef POFO_ROM_H
#define POFO_ROM_H

#include "pofo.h"

/* Get/set functions below: state POFO_QUERY (-1) = query only; every call
   returns the previous value. Details: docs/INT61H.md. */

/* pofo_rom_version(buf, size): INT 60h/00h ROM version string ("1.072") into
   buf, at most size - 1 chars + terminator (size 0 writes nothing). Returns
   the full length (>= size means cut). */
int pofo_rom_version();

/* pofo_rom_int9_revector(state): INT 61h/20h, ROM restoring of the INT 9h
   vector; 0 disable, 1 enable. */
int pofo_rom_int9_revector();

/* pofo_rom_app(): INT 60h/02h current application: 0 none, 1 Worksheet,
   2 Diary, 3 Editor, 4 Address Book, 5 Calculator, 6 Setup, 7 Apps menu. */
int pofo_rom_app();

/* pofo_rom_bios_version(buf, size): INT 61h/2Ch, as pofo_rom_version. */
int pofo_rom_bios_version();

/* pofo_rom_tick_speed(state): INT 61h/1Eh; 0 = tick every 128 s, 1 = every
   second (more power). */
int pofo_rom_tick_speed();

/* pofo_rom_refresh_state(state): INT 61h/1Fh, ROM screen refresh on key
   (low byte) and NMI (high byte); each 0 off, 1 on. */
int pofo_rom_refresh_state();

/* pofo_rom_space(state): INT 61h/24h, what is mapped at C000:0..DFFF:F;
   state = (ccm << 8) | rom. rom: 0 internal apps ROM, 1 CCM A:, 2 CCM B:,
   3 expansion ROM. ccm: 0 CCM drives disabled, 1 A: / 2 B: permanently
   enabled. Use with care. */
int pofo_rom_space();

/* pofo_rom_power(state): INT 61h/26h, low battery: 0 power down, 1 prevent
   with warning, 2 prevent silently. */
int pofo_rom_power();

/* pofo_rom_language(state): INT 61h/28h; state = (text << 8) | keyboard,
   each 1..3. A byte with bit 7 set is left unchanged. */
int pofo_rom_language();

/* pofo_rom_off(): INT 61h/2Dh, turns the system off (like OFF); returns
   after the next power-on. */
void pofo_rom_off();

#endif
