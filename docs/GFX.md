# gfx - 240x64 monochrome graphics

Public header: `include/pofo_gfx.h` (function reference and the PFF font
format are documented there). Module sources: `src/gfx/`, one public
function per file. Internal header `src/gfx/pofo_gfx__int.h` is used only
inside the module.

Functions: `pofo_gfx_mode`, `_target`, `_clear`, `_clip`, `_pattern`,
`_pixel`, `_hline`, `_vline`, `_fill`, `_rect`, `_font`, `_text`,
`_text_w`, `_line_pitch`, `_bitmap`, `_flush`.

## Video RAM

- The ROM video RAM is at `B000:0000`. In graphics mode (`pofo_gfx_mode(1)`,
  INT 10h AL=04h) 1920 bytes are used: 240x64 pixels, 30 bytes per row.
- Pixel (x, y) is at offset `y * 30 + x / 8`; pixel `x % 8 == 0` is bit 7
  (leftmost), `1` = dark.
- Drawing functions write only the target buffer and clip to the screen and
  to the clip rectangle (`pofo_gfx_clip`); `clear` and `flush` ignore the
  clip.

## Drawing modes

Every drawing function draws "source pixels through a mask"; the mode
(`POFO_GFX_*`) decides what happens to the source pixels:

| mode | value | source pixels |
|------|-------|---------------|
| `CLR`  | 0 | become light |
| `SET`  | 1 | become dark |
| `XOR`  | 2 | are inverted |
| `PAT`  | 3 | take the pattern (`pofo_gfx_pattern`) |
| `COPY` | 4 | the whole cell / area is written: source dark, the rest light |

The pattern is byte-aligned to VRAM: low byte for even absolute rows, high
byte for odd rows, bit 7 = leftmost pixel of each aligned 8-pixel byte.
Values above `POFO_GFX_COPY` behave as `COPY` in every function.

| function | source | `COPY` |
|----------|--------|--------|
| `fill`, `hline`, `vline`, `rect`, `pixel` | the rectangle | same as `SET` |
| `text` | glyph pixels in the cell | opaque text: cell columns (clipped) x rows are glyph dark / background light |
| `bitmap` | dark bits inside `mask` (`mask` 0 = all) | dark and light pixels inside `mask` |

## Back buffer

`pofo_gfx_target(offset)` selects the VRAM offset all drawing goes to.

- `POFO_GFX_FRONT` (0, default): drawing goes straight to the front copy at
  `B000:0000`.
- `pofo_gfx_target(POFO_GFX_BACK)` (`0x0780`): back buffer in the free VRAM range
  `0780h-0EFFh` (1920 bytes, does not overlap `0000h-077Fh`).

## Flush

`pofo_gfx_flush(y0, y1)` sends rows `y0..y1` to the HD61830 LCD controller
(ports `8010h` data / `8011h` command).

- Target 0: all bytes of the rows are sent.
- Target != 0: the back buffer rows are compared with the front copy at
  `0000h` (what the LCD shows); only changed spans are sent and copied to
  the front copy.
- The controller bit order is reversed relative to VRAM: in controller RAM
  pixel `x % 8 == 0` is bit 0, so every byte is bit-reversed on the way out
  (table `pofo_gfx__rev`).

## Text and bitmaps at the top edge

`pofo_gfx_text` and `pofo_gfx_bitmap` access the buffer with word
read-modify-write. For a buffer at offset 0, the byte before row 0 is at
offset `FFFFh` and a word access there would wrap. The functions therefore
address that byte through the 4 KB VRAM mirror (`+1000h`); it is read and
written back unchanged.

## Fonts

`pofo_gfx_font(ptr)` takes PFF1 font data in DS (format: top of
`include/pofo_gfx.h`). The module never reads files: load a `.PFF` file
yourself or compile the data in. The data must stay valid while the font is
in use. Until a font is set, text draws nothing.

Two optional built-in fonts (X11 misc-fixed, public domain) live in the
separate module `pff` (`include/pofo_pff.h`, no dependency on `gfx`):
`pofo_pff_6x9` (6x9, pitch 9) and `pofo_pff_4x6` (4x6, pitch 6), ASCII
32..126. Each is linked only when referenced, e.g.
`pofo_gfx_font(pofo_pff_6x9)`. `tools/font2c.py` converts BDF/PCF fonts to
PFF1 files or C arrays (see `tools/README.md`).

## Build notes

- Tested with `-0 -Md -C-c -C-f` and the default convention; the module
  follows `__CALLER_SAVES__` / `__FIRST_ARG_IN_AX__` like the others.
- bcc `-O` together with `-C-f` can miscompile a call nested in the first
  argument of another call (the peephole optimiser moves the inner stack
  cleanup past the outer call). The module avoids that pattern; avoid it in
  your own code too, e.g. assign the inner result to a variable first.
- Requires SS == DS (tiny model `.COM`), as the rest of the library.

## Example

```c
#include "pofo_gfx.h"

pofo_gfx_mode(1);
pofo_gfx_target(POFO_GFX_BACK);
pofo_gfx_clear(0);
pofo_gfx_rect(0, 0, 240, 64, POFO_GFX_SET);
pofo_gfx_flush(0, 63);
```
