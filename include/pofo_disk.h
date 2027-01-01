#ifndef POFO_DISK_H
#define POFO_DISK_H

#include "pofo.h"

/* pofo_disk_size(): INT 61h Fn 08h, size of the internal disk C: in
   Kbytes. */
int pofo_disk_size();

/* pofo_disk_valid(drive): INT 61h Fn 0Bh, whether a CCM is present and
   readable in drive 0 (A:) or 1 (B:). Returns 1 if it is, else 0. */
int pofo_disk_valid();

/* pofo_disk_format(drive): INT 61h Fn 07h, formats the CCM in drive 0
   (A:) or 1 (B:). DESTROYS ALL DATA on the card. Returns 0 on success,
   else the INT 13h error code. Drive 2 (internal disk) is refused by
   the ROM without any effect and returns 0. */
int pofo_disk_format();

/* pofo_disk_setsize(kb): INT 61h Fn 09h, formats the internal disk C:
   with the size kb (rounded down to a multiple of 8, at least 8);
   the rest of the RAM stays for programs. DESTROYS ALL FILES on C:. On
   success the system reboots and the call does not return. Returns
   only if kb is out of range, with the maximum possible size in
   Kbytes. */
int pofo_disk_setsize();

#endif
