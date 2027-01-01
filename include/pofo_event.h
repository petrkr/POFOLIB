#ifndef POFO_EVENT_H
#define POFO_EVENT_H

#include "pofo.h"

/* Event types. */
#define POFO_EV_SCREEN_MODE 0x0001  /* the ROM restored the program's video
                                       mode after running one of its
                                       applications (Setup, Editor, Diary,
                                       ...) inside the program's INT 16h
                                       call; the graphics screen contents
                                       are lost */
#define POFO_EV_ALL         0xFFFF  /* for pofo_event_done */

/* Passed to the handler by address; valid during the call only. May only
   grow at the end. */
typedef struct {
    unsigned code;      /* type-specific; POFO_EV_SCREEN_MODE: the video mode */
} pofo_event_t;

/* Handler: return value is type-specific, 0 if none (POFO_EV_SCREEN_MODE
   ignores it). */
typedef int (*pofo_event_fn)();   /* int fn(pofo_event_t *ev); read-only */

/* pofo_event_init(type, fn): installs the INT 10h and INT 16h hooks (INT
   21h AH=35h/25h) for the event type and sets its handler. Returns 0, or
   nonzero for an unknown type, fn NULL or the hooks already installed
   (nothing changes).

   POFO_EV_SCREEN_MODE: called immediately when the ROM restores the
   program's video mode after it ran one of its applications inside the
   program's INT 16h call. The screen contents are gone at that point:
   repaint it (and flush, if the program uses a flushed mode). ev->code is
   the video mode.

   Only a program that keeps a graphics mode is served reliably: the hook
   fires on INT 10h AH=00h with AL = the video mode the program had when it
   entered INT 16h. In text mode the ROM does not change the video mode and
   restores the text screen itself, so no event is raised.

   Restrictions: the handler runs inside the ROM's INT 16h, on the
   program's stack (which must be large enough, and must be in the
   program's data segment, SS == DS), with interrupts enabled and
   DS = ES = the segment pofo_event_init ran with. It must not call DOS
   (INT 21h) or INT 16h. It may use INT 10h, INT 61h, video RAM and
   pofo_gfx. Mode changes made by the handler do not re-enter it. */
int pofo_event_init();

/* pofo_event_done(type): removes the hooks of the type (POFO_EV_ALL: all).
   Call it before the program exits: the vectors would otherwise point into
   freed memory. Returns 0, 1 if the hooks are not installed (or the type
   is unknown), or 2 / 4 (bits, may be combined) if the INT 10h / INT 16h
   vector no longer points to the hook (someone hooked on top of it); such
   a vector is left as it is, the other one is restored. */
int pofo_event_done();

#endif
