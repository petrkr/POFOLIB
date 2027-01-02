#ifndef POFO_ROM_H
#define POFO_ROM_H

#include "pofo.h"

/* pofo_rom_version(buf, size): copies the ROM version string
   (INT 60h/00h, e.g. "1.072") into the caller's buf, at most size - 1
   characters plus the terminator; size 0 writes nothing. Returns the
   full length of the version string, so a result >= size means it was
   cut. */
int pofo_rom_version();

/* pofo_rom_int9_revector(state): INT 61h Fn 20h, the ROM's automatic
   restoring of the INT 9h vector. state 0 = disable, 1 = enable,
   POFO_QUERY (-1) = query only. Returns the previous state (0 disabled, 1 enabled). */
int pofo_rom_int9_revector();

/* pofo_rom_app(): INT 60h Fn 02h, the current application: 0 none,
   1 Worksheet, 2 Diary, 3 Editor, 4 Address Book, 5 Calculator, 6 Setup,
   7 Applications menu. */
int pofo_rom_app();

/* pofo_rom_bios_version(buf, size): INT 61h Fn 2Ch, same as
   pofo_rom_version (copy, terminator, return value). */
int pofo_rom_bios_version();

/* pofo_rom_tick_speed(state): INT 61h Fn 1Eh, clock tick speed. state
   0 = tick every 128 s, 1 = every second (uses more power), POFO_QUERY (-1) = query
   only. Returns the previous value. */
int pofo_rom_tick_speed();

/* pofo_rom_refresh_state(state): INT 61h Fn 1Fh, whether the ROM
   refreshes the screen on a key (low byte) and on an NMI (high byte);
   each byte 0 = off, 1 = on. state POFO_QUERY (-1) = query only. Returns the
   previous value (the ROM does not return it on set, so the wrapper
   queries first). */
int pofo_rom_refresh_state();

/* pofo_rom_space(state): INT 61h Fn 24h, what is mapped at C000:0..DFFF:F.
   state = (ccm << 8) | rom; rom (low byte) 0 = internal applications
   ROM, 1 = CCM card A:, 2 = CCM card B:, 3 = expansion ROM; ccm (high
   byte) 0 = CCM drives disabled, 1 = A: permanently enabled, 2 = B:
   permanently enabled. state POFO_QUERY (-1) = query only. Returns the previous
   state. Use with care: swapping the internal ROM out from under
   running ROM code. */
int pofo_rom_space();

/* pofo_rom_power(state): INT 61h Fn 26h, behaviour on low battery.
   state 0 = normal power-down, 1 = prevent it but display a warning,
   2 = prevent it silently, POFO_QUERY (-1) = query only. Returns the previous
   value. */
int pofo_rom_power();

/* pofo_rom_language(state): INT 61h Fn 28h, state = (text << 8) |
   keyboard language (1..3, see docs/INT61H.md). A byte with bit 7 set
   is left unchanged; POFO_QUERY (-1) = query only. Returns the previous value. */
int pofo_rom_language();

/* pofo_rom_off(): INT 61h Fn 2Dh, turns the system off (like OFF at the
   command line). Returns after the user switches it on again. */
void pofo_rom_off();

#endif
