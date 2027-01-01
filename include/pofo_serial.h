#ifndef POFO_SERIAL_H
#define POFO_SERIAL_H

#include "pofo.h"

/* pofo_serial_params(): INT 61h Fn 19h, serial port 1 parameters in the
   INT 14h Fn 0 (initialize) format: bits 7-5 baud code, 4-3 parity,
   2 stop bits, 1-0 word length. Returns 0..255, or -1 if no serial port
   is installed. The ROM ignores the port number. */
int pofo_serial_params();

/* pofo_serial_id(): INT 61h Fn 1Ah, peripheral ID byte of the attached
   peripheral. Returns the ID (an ID with bit 7 set reads as 80h), or -1
   if no peripheral is installed. */
int pofo_serial_id();

/* pofo_serial_setid(kind, id): INT 61h Fn 1Bh, makes the BIOS treat a
   peripheral with the ID byte id as serial (kind 0) or parallel
   (kind 1) compatible. Any other kind does nothing. */
void pofo_serial_setid();

/* pofo_serial_preset(entry, port, value): INT 61h Fn 1Ch/0, stores
   port and value in the peripheral data table entry 4..9 and writes
   value to the I/O port at once. The ROM repeats the writes of all
   entries with a non-zero port on every power-up. Entries 0..3 are
   reserved and a call for them is ignored. Set port to 0 to release an
   entry. */
void pofo_serial_preset();

/* pofo_serial_entry(entry, valuep): INT 61h Fn 1Ch/1, returns the I/O
   port of the table entry 4..9 and stores its value in *valuep. */
int pofo_serial_entry();

#endif
