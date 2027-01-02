# gfx - 240x64 monochrome graphics

Header `include/pofo_gfx.h` (functions, PFF font format); sources `src/gfx/`.
Coordinates are signed pixels, origin top left, clipped to the screen and the
clip rectangle (`clear` and `flush` ignore the clip).

## Video RAM

- ROM VRAM at `B000:0000`; graphics mode (`pofo_gfx_mode(1)`, INT 10h
  AL=04h) uses 1920 bytes: 30 per row, pixel (x, y) at `y * 30 + x / 8`,
  `x % 8 == 0` = bit 7, 1 = dark.
- `pofo_gfx_target(offset)`: `POFO_GFX_FRONT` (0, default) draws straight to
  the front copy; `POFO_GFX_BACK` (`0780h`, 1920 bytes in the free range
  `0780h-0EFFh`) is a back buffer.
- `pofo_gfx_flush(y0, y1)` sends rows to the HD61830 (ports 8010h data /
  8011h command). Target 0: all bytes. Back buffer: diffed against the front
  copy at `0000h` (= the LCD), only changed spans are sent and copied. The
  controller's bit order is reversed (bytes go through `pofo_gfx__rev`).
- `text`/`bitmap` use word read-modify-write; the byte before row 0 is
  addressed through the 4 KB VRAM mirror (`+1000h`) to avoid wrapping.

## Drawing modes

Functions draw source pixels through a mask; the mode says what happens to
them. Values above `POFO_GFX_COPY` act as `COPY`.

| mode | value | source pixels |
|------|-------|---------------|
| `CLR` | 0 | become light |
| `SET` | 1 | become dark |
| `XOR` | 2 | are inverted |
| `PAT` | 3 | take the pattern (`pofo_gfx_pattern`) |
| `COPY` | 4 | whole cell/area written: source dark, rest light |

Pattern: low byte = even absolute rows, high byte = odd rows, bit 7 =
leftmost pixel of each aligned 8-pixel byte.

| function | source | `COPY` |
|----------|--------|--------|
| `fill`, `hline`, `vline`, `rect`, `pixel` | the rectangle | = `SET` |
| `text` | glyph pixels | opaque: clipped cell is glyph dark, background light |
| `bitmap` | dark bits inside `mask` (0 = all) | dark and light pixels inside `mask` |

## Fonts

- `pofo_gfx_font(ptr)` takes PFF1 data in DS (must stay valid); returns 0 or
  nonzero if unsupported (the previous font stays). No font: text draws
  nothing. The module reads no files; loading one from DOS: see
  [DOS.md](DOS.md) (read quirk).
- Built-in fonts (module `pff`, `include/pofo_pff.h`, no `gfx` dependency,
  linked only when referenced; X11 misc-fixed, public domain):
  `pofo_pff_6x9` (pitch 9), `pofo_pff_4x6` (pitch 6), ASCII 32..126.
- `tools/font2c.py` converts BDF/PCF to PFF1 files or C arrays
  (`tools/README.md`).

## Build notes

- Tested with the default convention and `-0 -Md -C-c -C-f`; requires
  SS == DS.
- bcc `-O` with `-C-f` can miscompile a call nested in the first argument of
  another call (the peephole optimiser moves the inner stack cleanup past the
  outer call). Avoid it: assign the inner result to a variable first.

## Example

```c
#include "pofo_gfx.h"

pofo_gfx_mode(1);
pofo_gfx_target(POFO_GFX_BACK);
pofo_gfx_clear(0);
pofo_gfx_rect(0, 0, 240, 64, POFO_GFX_SET);
pofo_gfx_flush(0, 63);
```
