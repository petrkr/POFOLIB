#ifndef POFO_SERIAL_H
#define POFO_SERIAL_H

#include "pofo.h"

/* pofo_serial_params(): INT 61h/19h, serial port 1 parameters in INT 14h Fn 0
   format (bits 7-5 baud code, 4-3 parity, 2 stop, 1-0 word length). Returns
   0..255, or -1 if no serial port. The ROM ignores the port number. */
int pofo_serial_params();

/* pofo_serial_id(): INT 61h/1Ah, ID byte of the attached peripheral (bit 7
   set reads as 80h); -1 if none. */
int pofo_serial_id();

/* pofo_serial_setid(kind, id): INT 61h/1Bh, BIOS treats a peripheral with
   this ID as serial (kind 0) or parallel (kind 1) compatible; other kinds
   do nothing. */
void pofo_serial_setid();

/* pofo_serial_preset(entry, port, value): INT 61h/1Ch/0, stores port and
   value in peripheral data table entry 4..9 and writes value to the port
   now and on every power-up (port 0 releases the entry). Entries 0..3 are
   reserved, ignored. */
void pofo_serial_preset();

/* pofo_serial_entry(entry, valuep): INT 61h/1Ch/1, returns the port of entry
   4..9 and stores its value in *valuep. */
int pofo_serial_entry();

#endif
