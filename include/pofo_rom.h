#ifndef POFO_ROM_H
#define POFO_ROM_H

#include "pofo.h"

/* pofo_rom_version(buf, size): copies the ROM version string
   (INT 60h/00h, e.g. "1.072") into the caller's buf, at most size - 1
   characters plus the terminator; size 0 writes nothing. Returns the
   full length of the version string, so a result >= size means it was
   cut. */
int pofo_rom_version();

#endif
