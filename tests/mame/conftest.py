"""POFOLIB MAME tests: session fixtures (MAME with a fresh NVRAM + A: card)."""

import os
import shutil
import subprocess
import sys
import threading
import time

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from harness.mamectl import Artifacts, MameCtl, Rows, build_mame_cmd, start_mame  # noqa: E402

MAME = os.getenv("MAME", "mame")
MAME_ROMPATH = os.getenv("MAME_ROMPATH", os.path.expanduser("~/.mame/roms"))
CARD_IMG = os.getenv("CARD_IMG", os.path.join(HERE, "build", "ccma_ram"))
BOOT_SETTLE = float(os.getenv("BOOT_SETTLE", "1.0"))
MAME_TIMEOUT = int(os.getenv("MAME_TIMEOUT", "240"))
CARD_ID_FILE = os.getenv("CARD_ID_FILE", os.path.join(HERE, "build", "card_id"))
KEEP_RUN = os.getenv("KEEP_RUN", "0") == "1"
# Optional: a MAME build with the smartcable expansion device. When set, the
# session runs that binary with `-exp smartcable` (enables test_smartcable.py).
MAME_SMARTCABLE = os.getenv("POFO_MAME_SMARTCABLE")


@pytest.fixture(scope="session")
def run_dir():
    if not os.path.isfile(CARD_IMG):
        pytest.fail(f"{CARD_IMG} missing - run `make -C tests/mame` first (pytest never builds)")
    base = os.path.join(HERE, "build", "run")
    os.makedirs(base, exist_ok=True)
    d = os.path.join(base, time.strftime("%Y%m%d-%H%M%S") + f"-{os.getpid()}")
    os.makedirs(os.path.join(d, "nvram", "pofo"))
    shutil.copy(CARD_IMG, os.path.join(d, "nvram", "pofo", "ccma_ram"))
    return d


@pytest.fixture(scope="session")
def mame_ctl(run_dir):
    if MAME_SMARTCABLE:
        cmd = build_mame_cmd(MAME_SMARTCABLE, MAME_ROMPATH, run_dir, ["-exp", "smartcable"])
    else:
        cmd = build_mame_cmd(MAME, MAME_ROMPATH, run_dir)
    proc = start_mame(cmd, os.path.join(run_dir, "cmd"), cwd=run_dir)
    ctl = MameCtl(os.path.join(run_dir, "cmd"), proc.stdout,
                  log_path=os.path.join(run_dir, "console.log"))
    # Backstops against a hung MAME: Lua watchdog + pytest-side kill.
    killer = threading.Timer(MAME_TIMEOUT + 30, proc.kill)
    killer.daemon = True
    killer.start()
    try:
        ctl.watchdog(MAME_TIMEOUT)
        ctl.settle(BOOT_SETTLE)
        ctl.run_initial(open(CARD_ID_FILE).read().strip())
        yield ctl
    finally:
        killer.cancel()
        ctl.shutdown()
        try:
            proc.wait(timeout=10)
        except subprocess.TimeoutExpired:
            proc.kill()
        ctl.close()
        if not KEEP_RUN and not os.getenv("KEEP_RUN"):
            # keep artifacts; drop only the bulky MAME state
            shutil.rmtree(os.path.join(run_dir, "nvram"), ignore_errors=True)


@pytest.fixture
def artifacts(mame_ctl, run_dir, request):
    return Artifacts(mame_ctl, run_dir, request.node.nodeid.rsplit("::", 1)[-1])


@pytest.fixture(params=["DEF", "CC"])
def variant(request):
    """Every test runs against both builds: DEF = default convention
    (<NAME>.COM), CC = -C-c -C-f (<NAME>C.COM)."""
    return request.param


class Com:
    """Runs a test program on the Portfolio through A:RUN.BAT, which prints
    "BEGIN <name>", runs it and prints "END <name>"."""

    def __init__(self, ctl, artifacts, variant="DEF"):
        self.suffix = "C" if variant == "CC" else ""
        self.variant = variant
        self.ctl = ctl
        self.artifacts = artifacts
        self._n = 0
        self._ensure_prompt()

    def _ensure_prompt(self):
        """A failed test can leave a program waiting for a key; try to get
        back to the DOS prompt, else abort the session (state is unknown)."""
        for keys in ([], ["esc", "enter"], ["esc", "esc", "enter", "enter"]):
            for k in keys:
                self.ctl.press(k)
            rows = self.ctl.wait_text("a>", 2.0)
            if any(r.startswith("a>") for r in rows):
                return
        pytest.exit("MAME session wedged: no DOS prompt, aborting", returncode=2)

    def start(self, name):
        """name = base program name (e.g. "TMENU"); the variant's .COM is run."""
        self.name = name + self.suffix
        self.ctl.type_line("A:RUN " + self.name)

    def wait(self, needle, timeout=10.0):
        """Wait until `needle` is on screen; returns the screen."""
        rows = self.ctl.wait_text(needle, timeout)
        assert any(needle in r for r in rows), f"{needle!r} not on screen: {list(rows)}"
        return rows

    def snap(self, rows=None, label=None):
        """Save screenshot + text + raw VRAM of the current state."""
        self._n += 1
        label = label or f"snap_{self._n}"
        rows = rows or self.ctl.screen()
        self.artifacts.screenshot()
        self.artifacts.save_text(rows, label)
        self.artifacts.save_vram(rows.raw)
        return rows

    def key(self, name):
        self.ctl.press(name)

    def finish(self, name=None, check_begin=True, timeout=15.0):
        """Wait for END; returns the rows between BEGIN and END (all rows
        above END if the program cleared the screen) as Rows with .raw/.all."""
        name = name + self.suffix if name else self.name
        rows = self.wait("END " + name, timeout)
        self.snap(rows, "final")
        all_rows = list(rows)
        end = max(i for i, r in enumerate(all_rows) if r.startswith("END " + name))
        begin = next((i for i, r in enumerate(all_rows) if r.startswith("BEGIN " + name)), None)
        if check_begin:
            assert begin is not None, f"BEGIN {name} not on screen: {all_rows}"
        body = Rows(r.rstrip() for r in all_rows[(begin + 1) if begin is not None else 0:end])
        body.raw, body.all = rows.raw, tuple(all_rows)
        return body


@pytest.fixture
def com(mame_ctl, artifacts, variant):
    return Com(mame_ctl, artifacts, variant)


@pytest.fixture
def run_com(com):
    """run_com("TTINY") -> rows between BEGIN and END."""
    def _run(name, check_begin=True):
        com.start(name)
        return com.finish(name, check_begin)
    return _run
