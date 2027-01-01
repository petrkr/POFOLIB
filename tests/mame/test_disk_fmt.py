import shutil

from pofotest.mame.mame import Mame
from pofotest.mame.run import Runner

from conftest import SUFFIX


def _mame(c):
    return Mame(mame=c.mame, nvram="fresh", card_a=c.card, run_base=c.run_base,
                timeout=c.timeout, ready_timeout=c.ready_timeout).launch()


def test_disk_format_card(pofo_cfg, variant):
    """07h formats A:. Runs in a MAME of its own (the card image is a
    copy): the program formats A: while running from it, registers are
    checked, drive 2 is refused without effect; afterwards the card is
    empty (DIR finds no file)."""
    m = _mame(pofo_cfg)
    try:
        m.throttle(False)
        m.boot()
        r = Runner(m)
        r.start("TDFMT" + SUFFIX[variant])
        rows = r.wait("A 1")
        assert "B 1 " in "\n".join(rows), list(rows)
        a = [x for x in rows if x.startswith("A ")][0].split()
        b = [x for x in rows if x.startswith("B ")][0].split()
        assert a[1] == "1" and a[2] == b[2] and a[3] == "0" and a[4] == "0" and a[5] == "ok", list(rows)
        m.keys.combo("ctrl", "c")
        m.keys.press("y")
        r.ensure_prompt()
        m.keys.type_line("dir a:")
        m.settle(2.0)
        text = m.screen.read().text()
        assert "File not found" in text, text
    finally:
        m.close()
        shutil.rmtree(m.run_dir + "/nvram", ignore_errors=True)


def test_disk_setsize(pofo_cfg, variant):
    """09h formats C: to 64 K and reboots, in a MAME of its own (the
    internal disk is the fresh NVRAM's); 08h reports the new size."""
    m = _mame(pofo_cfg)
    try:
        m.throttle(False)
        m.boot()
        r = Runner(m)
        r.start("TDSETS" + SUFFIX[variant])
        m.settle(5.0)
        r.ensure_prompt()
        rows = r.run("TDISK" + SUFFIX[variant])
        assert rows[0].split()[:2] == ["S", "64"], list(rows)
    finally:
        m.close()
        shutil.rmtree(m.run_dir + "/nvram", ignore_errors=True)
