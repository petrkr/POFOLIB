# Changelog

## 0.0.1 - 2026-12-19

Initial release.

- Atari Portfolio ROM services (INT 60h/61h): screen (clear, cursor,
  gotoxy, save/restore), box, dialogs (+ extent), menu, line edit.
- `tiny`: minimal string/console/number formatting without libc.
- `smartcable`: Smart Parallel Interface transfers (INT 61h AH=30h).
- One public function per file; `pofo.mk` builds a per-project `libpofo.a`
  with the project's own bcc flags, so only used functions are linked.
  Optional module subset; `-C-c` / `-C-f` convention macros derived from
  the flags (`pofo_cflags`).
- Works in both bcc calling conventions (default and `-C-c -C-f`).
- Version in `include/pofo.h` (`POFO_VERSION*`), `$(POFO_VERSION)` in `pofo.mk`.
- Tests: `tests/link` (build/link checks), `tests/mame` (stock MAME,
  every module in both conventions). See `docs/TESTING.md`.
- `examples/`: one program per module, `lowmem` with its own `start.c`.
