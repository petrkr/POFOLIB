#ifndef POFO_DISK_H
#define POFO_DISK_H

#include "pofo.h"

/* pofo_disk_size(): INT 61h/08h, size of C: in Kbytes. */
int pofo_disk_size();

/* pofo_disk_valid(drive): INT 61h/0Bh; 1 if drive 0 (A:) or 1 (B:) holds a
   readable CCM, else 0. */
int pofo_disk_valid();

/* pofo_disk_format(drive): INT 61h/07h, formats the CCM in drive 0 or 1;
   DESTROYS ALL DATA. Returns 0 or the INT 13h error code. Drive 2 is
   refused by the ROM and returns 0. */
int pofo_disk_format();

/* pofo_disk_setsize(kb): INT 61h/09h, formats C: to kb (rounded down to a
   multiple of 8, min 8); DESTROYS ALL FILES on C:. On success reboots and
   does not return; if kb is out of range returns the maximum in Kbytes. */
int pofo_disk_setsize();

#endif
