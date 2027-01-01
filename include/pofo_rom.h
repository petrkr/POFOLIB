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
   -1 = query only. Returns the previous state (0 disabled, 1 enabled). */
int pofo_rom_int9_revector();

#endif
