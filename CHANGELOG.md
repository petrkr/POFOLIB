# Changelog

## 1.0.0 - 2027-01-02

First release.

- `screen`: clear, modes, cursor, virtual screen, save/restore, status line.
- `box`: single/double boxes.
- `dialog`: message and error windows, extent.
- `menu`: ROM menu, size, draw.
- `edit`: ROM line editor.
- `gfx`: 240x64 graphics: primitives, PFF1 text, bitmaps, back buffer, flush.
- `pff`: built-in 6x9 and 4x6 fonts.
- `event`: repaint hook after ROM applications.
- `rom`: version, application, power, tick speed, language, ROM space, off.
- `sound`: effects, tones, DTMF, sound settings.
- `disk`: C: size/format, CCM valid/format.
- `serial`: port parameters, peripheral ID and data table.
- `smartcable`: Smart Parallel Interface transfers (INT 61h/30h).
- `tiny`: string, console and number formatting without libc.
- One public function per file; `pofo.mk` builds a per-project `libpofo.a`
  with the project's bcc flags (both calling conventions), so only used
  functions link.
- Tests: `tests/link`, `tests/mame` (`docs/TESTING.md`); `examples/`.
