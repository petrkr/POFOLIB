#ifndef POFO_EVENT_H
#define POFO_EVENT_H

#include "pofo.h"

/* Event types (docs/EVENT.md). */
#define POFO_EV_SCREEN_MODE 0x0001  /* ROM restored the program's video mode
                                       after running one of its applications
                                       inside INT 16h; graphics screen lost */
#define POFO_EV_ALL         0xFFFF  /* for pofo_event_done */

/* Passed to the handler by address, valid during the call only; may only
   grow at the end. */
typedef struct {
    unsigned code;      /* POFO_EV_SCREEN_MODE: the video mode */
} pofo_event_t;

/* Handler: int fn(pofo_event_t *ev); return value 0 (ignored for
   POFO_EV_SCREEN_MODE). */
typedef int (*pofo_event_fn)();

/* pofo_event_init(type, fn): hooks INT 10h/16h and sets the handler. Returns
   0, or nonzero for an unknown type, fn NULL or hooks already installed.
   Graphics-mode programs only (in text mode no event is raised). The handler
   runs inside the ROM's INT 16h on the program's stack (SS == DS, big
   enough), interrupts on, DS = ES = DS of the init call. It must not call
   DOS or INT 16h; INT 10h, INT 61h, VRAM and pofo_gfx are fine. */
int pofo_event_init();

/* pofo_event_done(type): removes the hooks (POFO_EV_ALL: all); call before
   exit. Returns 0; 1 not installed or unknown type; 2 / 4 (bits) if the
   INT 10h / INT 16h vector no longer points to the hook (left as is, the
   other one is restored). */
int pofo_event_done();

#endif
