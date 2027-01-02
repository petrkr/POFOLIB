# event - repaint after a ROM application

Header `include/pofo_event.h`; sources `src/event/`.

A graphics-mode program waiting in INT 16h loses its screen when Atari+S
(Setup), Editor, Diary, ... run: the ROM switches to text mode, runs the
application inside that INT 16h call, restores the mode, and INT 16h
returns only on the next key. `pofo_event_init` lets the program repaint
immediately.

## API

```c
#define POFO_EV_SCREEN_MODE 0x0001
#define POFO_EV_ALL         0xFFFF

typedef struct { unsigned code; } pofo_event_t;   /* may only grow at the end */
typedef int (*pofo_event_fn)(pofo_event_t *ev);

int pofo_event_init(unsigned type, pofo_event_fn fn);
int pofo_event_done(unsigned type);
```

| call | returns |
|------|---------|
| `pofo_event_init` | 0; nonzero for unknown type, `fn` NULL or hooks already installed |
| `pofo_event_done` | 0; 1 hooks not installed; 2 / 4 (bits) INT 10h / INT 16h vector no longer points to the hook (left alone, the other is restored) |

`POFO_EV_SCREEN_MODE`: the ROM restored the program's video mode after an
application; the graphics screen is lost. `ev->code` = the video mode; the
return value is ignored. `ev` is valid during the call only. Call
`pofo_event_done` before exit (vectors would point into freed memory).

## How it works

- The INT 16h hook counts nesting and records the video mode (BIOS
  `0040:0049`) of the outermost call.
- The INT 10h hook watches `AH=00h` with `AL` = the recorded mode inside INT
  16h: the ROM restoring the mode. It passes the call on, runs the handler,
  and returns; the ROM does not clear the screen afterwards.
- Hook state lives in the code segment (works with `pofo_crt0`, DS != CS).

## Handler restrictions

Runs inside the ROM's INT 16h, on the program's stack, interrupts enabled,
`DS = ES` = DS of the init call.
- No DOS (INT 21h), no INT 16h. INT 10h, INT 61h, VRAM and `pofo_gfx` are
  fine; a mode change from the handler does not re-enter it.
- Stack large enough; `SS == DS`.
- Graphics-mode programs only: in text mode the ROM restores the screen
  itself and no event is raised.
- ROM applications need ~17 KB free memory: a `.COM` owns all memory, so
  release the rest (INT 21h AH=4Ah) and keep the stack inside the kept block.

## Example

```c
static int on_event(ev)
pofo_event_t *ev;
{
    paint();                    /* clear, draw, pofo_gfx_flush */
    return 0;
}

/* memory already trimmed */
pofo_gfx_mode(1);
pofo_event_init(POFO_EV_SCREEN_MODE, on_event);
paint();
while ((key() & 0xFF) != 'q')   /* INT 16h AH=00h */
    ;
pofo_event_done(POFO_EV_SCREEN_MODE);
pofo_gfx_mode(0);
```

Test: `tests/mame/progs/t_event.c`, `tests/mame/test_event.py`.
