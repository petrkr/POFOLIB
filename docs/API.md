# POFOLIB API overview

Each module has one header with a doc comment per function; ROM register
details are in [INT60H.md](INT60H.md) / [INT61H.md](INT61H.md).

| header | prefix | does |
|--------|--------|------|
| `pofo.h` | `POFO_` | version, `POFO_QUERY`, coordinates, enums, error codes |
| `pofo_screen.h` | `pofo_screen_` | clear, modes, cursor, virtual screen, save/restore, status line |
| `pofo_box.h` | `pofo_box_` | draw boxes |
| `pofo_dialog.h` | `pofo_dialog_` | message / error windows, extent |
| `pofo_menu.h` | `pofo_menu_` | ROM menu, size |
| `pofo_edit.h` | `pofo_edit_` | line editor |
| `pofo_gfx.h` | `pofo_gfx_` | 240x64 graphics ([GFX.md](GFX.md)) |
| `pofo_pff.h` | `pofo_pff_` | built-in PFF1 fonts |
| `pofo_event.h` | `pofo_event_` | repaint after ROM applications ([EVENT.md](EVENT.md)) |
| `pofo_rom.h` | `pofo_rom_` | ROM version, application, power, tick, language, ... |
| `pofo_sound.h` | `pofo_sound_` | effects, tones, DTMF, sound settings |
| `pofo_disk.h` | `pofo_disk_` | C: size/format, CCM valid/format |
| `pofo_serial.h` | `pofo_serial_` | serial params, peripheral ID/preset |
| `smartcable.h` | `smartcable_` | Smart Parallel Interface (INT 61h/30h) |
| `tiny.h` | `tiny_` | string, console, number formatting without libc |

## Conventions

- **Query/set**: `POFO_QUERY` (-1) = query only; set returns the previous
  value.
- **Positions**: `POFO_COORD(row, col)` and `POFO_XY(x, y)` give the same
  packed value (high byte row); read back with `POFO_COORD_ROW/COL` or
  `POFO_Y/X`. Graphics (`pofo_gfx_*`) uses `(x, y)` pixels.
- **Declarations** are K&R (`int f();`, bcc): no prototypes, arguments as in
  the header comment. Works with both bcc calling conventions.
- **SS == DS** required (tiny model `.COM`).
- **Names**: one public function per object, object names unique in 14
  characters (`ar` member limit), hence `smartcable_` and `tiny_` have no
  `pofo_` prefix.

## Errors

| module | failure |
|--------|---------|
| screen | `POFO_INVALID_SCREEN_MODE` / `POFO_INVALID_CURSOR_MODE` (-1) |
| dialog | `POFO_NO_MEMORY` (-1) |
| edit | `POFO_EDIT_TEXT_TOO_LONG` (-2) |
| gfx | `pofo_gfx_font` nonzero |
| event | `pofo_event_init/done` nonzero |
| disk | `pofo_disk_format` INT 13h code; `pofo_disk_setsize` returns max KB; `pofo_disk_valid` 0 |
| serial | `params`, `id` -1 |
| smartcable | ROM status, 0 ok, 6 sync missed |

Other modules return no error. Details: headers, INT60H/INT61H, GFX, EVENT,
[DOS.md](DOS.md) (ROM DOS read quirk).
