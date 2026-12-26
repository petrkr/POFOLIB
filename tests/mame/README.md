# POFOLIB MAME tests

Test programs (`progs/*.c`) run in stock MAME (`pofo` driver) from an A: card
image on a clean NVRAM; pytest compares the 40x8 screen text. MAME is driven
by POFOTEST (`POFOTEST ?= ../../../POFOTEST`). Full guide (card, writing
tests, variants, debugging, environment variables, CI):
[docs/TESTING.md](../../docs/TESTING.md).

## Quick start

Prerequisites: MAME with the `pofo` ROM set (`MAME_ROMPATH`, default
`~/.mame/roms`), bcc/dev86, mtools, python3, a POFOTEST checkout.

    make -C tests/mame                 # build progs + build/ccma_ram
    make -C tests/mame pofotest-venv   # once: .venv with pytest + pofotest
    make -C tests/mame test            # pytest; never rebuilds
    make -C tests mame                 # build + test (not part of `make -C tests`)

Every program is built and tested in both calling conventions (`DEF`, `CC`).
`CC` programs use `pofo_crt0` instead of bcc's DOS startup (see
`docs/TESTING.md`, Variants).

Results and artifacts: `build/run/<stamp>/` (`artifacts/<test>/`,
`console.log`, `ctl.log`). `~/.mame` is never touched.

## Smartcable tests (optional)

`test_smartcable.py` needs a MAME build with the smartcable expansion device
(TCP 127.0.0.1:9997). Run with `MAME=<path to that mame binary>`; without the
device the tests are skipped.

    MAME=/path/to/mame make -C tests mame
    MAME=/path/to/mame PYTEST_ARGS="-k smartcable" make -C tests/mame test

## Layout

- `conftest.py`: POFOTEST plugin + POFOLIB's `DEF`/`CC` variants
  (`variant`, `com`, `run_com`)
- `pytest.ini`, `test_*.py`, `progs/`, `Makefile`
