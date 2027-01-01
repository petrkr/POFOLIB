from pofotest.mame.screen import ScreenTimeout

PIC = "\n".join(["#" * 240] + ["#" + "." * 238 + "#"] * 62 + ["#" * 240])


def test_event(com):
    """A ROM application (Setup) run inside the program's INT 16h: when the
    ROM restores graphics mode 4 the handler repaints at once (the filled
    mark appears without any further key), exactly one event with the video mode 4 as its code. The BIOS
    mode byte at 0040:0049 is 4 in mode 4. Ends with 'q': done returns 0."""
    m = com.m
    com.start("TEVENT")
    m.wait_idle()
    wait = m.screen.wait_graphics
    wait("#" * 20, region=(10, 10, 20, 1))            # box row of the picture
    m.screen.wait_graphics("." * 24, region=(120, 40, 24, 1))   # no mark yet
    m.keys.combo("atari", "s")
    m.screen.wait("Setup")
    m.keys.press("esc")
    wait("#" * 24 + "\n" + "#" * 24, region=(120, 40, 24, 2))   # mark, no key
    wait("#" * 20, region=(10, 10, 20, 1))                       # picture kept
    m.keys.press("q")
    rows = com.finish(check_begin=False)
    row = next(r for r in rows if r.startswith("EVENT "))
    assert row.split()[1:] == ["4", "done", "0", "events", "1", "4"], row


def test_event_text(com):
    """Text-mode program: the ROM runs Setup inside INT 16h without any
    video mode change and restores the text screen itself, so the handler is
    never called (events 0, done 0)."""
    m = com.m
    com.start("TEVTEXT")
    m.wait_idle()
    m.screen.wait("EVTEXT READY")
    m.keys.combo("atari", "s")
    m.screen.wait("Setup")
    m.keys.press("esc")
    m.screen.wait("EVTEXT READY")                     # restored, no key yet
    m.keys.press("q")
    rows = com.finish(check_begin=False)
    row = next(r for r in rows if r.startswith("EVTEXT events"))
    assert row.split()[1:] == ["events", "0", "done", "0"], row
