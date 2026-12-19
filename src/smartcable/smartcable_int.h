#ifndef SMARTCABLE_INT_H
#define SMARTCABLE_INT_H

/* Library-internal declarations, not part of the public API. */

/* Byte count returned by the last INT 61h call (CX). */
extern unsigned int smartcable__count;

/* smartcable__call(action, buffer, size): INT 61h port call, returns
   the status (DL). Sets smartcable__count. */
int smartcable__call();

#endif
