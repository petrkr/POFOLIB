# event - repaint after a ROM application

Public header: `include/pofo_event.h`. Module sources: `src/event/`.

Functions: `pofo_event_init`, `pofo_event_done`. Event types: `POFO_EV_SCREEN_MODE`.

## Problem

A program in a graphics mode (INT 10h mode 4) waits for keys in INT 16h.
Atari+S (Setup), Editor, Diary and the other ROM applications run
entirely inside that INT 16h call: the ROM switches to text mode, runs the
application, switches back to the program's mode, and the program's
screen (`B000:0000-077F`) is gone. INT 16h returns only on the next real
key, so without help the program cannot repaint before the user presses
something.

## How it works

`pofo_event_init` hooks INT 10h and INT 16h.

- The INT 16h hook counts the nesting depth and records the video mode
  (BIOS `0040:0049`) when the outermost INT 16h call starts. The
  application the ROM runs calls INT 16h again; that is the nested depth.
- The INT 10h hook watches for `AH=00h` (set mode) while inside an INT
  16h call with `AL` = the recorded mode. That is the ROM restoring the
  program's mode after the application. The hook first passes the call on
  (the mode is set), then runs the handler with a `pofo_event_t` whose `code` is the video mode, and
  returns to the ROM, which does not clear the screen afterwards.

All hook state is kept in the code segment, so it works in programs where
DS is not CS (`pofo_crt0`).

## API

```c
#define POFO_EV_SCREEN_MODE 0x0001
#define POFO_EV_ALL         0xFFFF

typedef struct {
    unsigned code;      /* POFO_EV_SCREEN_MODE: the video mode */
} pofo_event_t;         /* may only grow at the end */

typedef int (*pofo_event_fn)(pofo_event_t *ev);

int pofo_event_init(unsigned type, pofo_event_fn fn);
int pofo_event_done(unsigned type);
```

- `pofo_event_init(type, fn)` installs the hooks and sets the handler of
  the type. Returns 0, or nonzero for an unknown type, `fn` NULL or hooks
  already installed.
- The handler receives the address of a `pofo_event_t` that is valid
  during the call only. Its return value is type-specific, 0 if none
  (`POFO_EV_SCREEN_MODE` ignores it).
- `pofo_event_done(type)` removes the hooks (`POFO_EV_ALL`: all). Returns
  0; 1 if the hooks are not installed; 2 / 4 (combined as bits) if the
  INT 10h / INT 16h vector no longer points to the hook. Such a vector is
  left alone, the other one is restored.

## When it fires

`POFO_EV_SCREEN_MODE`: the ROM restored the program's video mode after
running one of its applications (Setup, Editor, Diary, ...) inside the
program's INT 16h call; the graphics screen contents are lost.
`ev->code` is the video mode. In text mode no event is raised, see
below.

**Call `pofo_event_done()` before the program exits.** Otherwise the
vectors point into freed memory.

## Handler restrictions

The handler runs inside the ROM's INT 16h, on the program's stack, with
interrupts enabled and `DS = ES` = the DS of the `pofo_event_init` call.

- It must not call DOS (INT 21h) or INT 16h.
- It may use INT 10h, INT 61h, video RAM and `pofo_gfx`. Setting a video
  mode from the handler does not call it again.
- The stack must be large enough for the handler and the ROM calls it
  makes. `SS == DS` is required, as everywhere in the library.
- Graphics-mode programs only: in text mode the ROM does not change the
  video mode and restores the text screen itself, so no event is raised
  (and none is needed).
- The ROM applications need about 17 KB of free memory. A `.COM` owns
  all memory; release what the program does not need (INT 21h AH=4Ah)
  and keep the stack inside the kept block.

## Example

```c
#include "pofo_gfx.h"
#include "pofo_event.h"

static void paint()
{
    pofo_gfx_clear(0);
    pofo_gfx_rect(0, 0, 240, 64, POFO_GFX_SET);
    pofo_gfx_flush(0, 63);
}

static int on_event(ev)
pofo_event_t *ev;
{
    paint();                    /* ev->code == the video mode */
    return 0;
}

/* with the memory already trimmed, see above */
pofo_gfx_mode(1);
pofo_event_init(POFO_EV_SCREEN_MODE, on_event);
paint();
while ((key() & 0xFF) != 'q')   /* INT 16h AH=00h */
    ;
pofo_event_done(POFO_EV_SCREEN_MODE);
pofo_gfx_mode(0);
```

Test: `tests/mame/progs/t_event.c`, `tests/mame/test_event.py`.
