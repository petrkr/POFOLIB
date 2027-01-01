import shutil

from pofotest.mame.mame import Mame
from pofotest.mame.run import Runner


def test_rom_off(pofo_cfg):
    """INT 61h/2Dh switches the machine off for good in MAME (no key wakes
    it, a soft reset does not either), so it runs in a MAME of its own
    instead of the session's: the program prints OFF, calls
    pofo_rom_off() and must never print BACK."""
    c = pofo_cfg
    m = Mame(mame=c.mame, nvram="fresh", card_a=c.card, run_base=c.run_base,
             timeout=c.timeout, ready_timeout=c.ready_timeout).launch()
    try:
        m.throttle(False)
        m.boot()
        Runner(m).start("TROFF")
        m.screen.wait("OFF")
        m.settle(2.0)
        assert m.wait_idle(2.0)
        m.keys.press("space", "enter")
        m.settle(2.0)
        text = m.screen.read().text()
        assert "BACK" not in text, text
        assert "END" not in text, text
    finally:
        m.close()
        shutil.rmtree(m.run_dir + "/nvram", ignore_errors=True)
