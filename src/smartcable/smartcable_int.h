#ifndef SMARTCABLE_INT_H
#define SMARTCABLE_INT_H

/* Library-internal register entries (asm only), not part of the public API.

   smartcable__call:    AX = INT 61h function, DX = buffer, CX = size.
                        Returns AX = status (DL), CX = byte count.
                        Preserves SI, DI, BP, DS.
   smartcable__call0:   as smartcable__call with DX = CX = 0.
   smartcable__receive_r: DX = buffer, CX = size, BX = received pointer.
                        Returns AX = status; *received = count clamped
                        to size. */

#endif
