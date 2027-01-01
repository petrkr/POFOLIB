import re


def test_vscr(com):
    """Cursor mode get, virtual screen position get/set/move with
    clamping, refresh (must not disturb anything) and the status line:
    shown at row 7, removed again with the covered text restored."""
    com.start("TVSCR")
    on = com.snap(com.wait("SLTEST"), "status_on")
    assert re.search(r"\d\d:\d\d", on[7]), list(on)
    com.key("enter")
    off = com.snap(com.wait("SLOFF"), "status_off")
    assert off[0].startswith("SLTEST") and off[7].strip() == "", list(off)
    com.key("enter")
    rows = com.finish(check_begin=False)
    cur = rows[0].split()
    # C <initial> <previous after set underline> <now underline>
    assert cur[0] == "C" and cur[2] == cur[1] and cur[3] == "1", cur
    assert rows[1].split() == ["V", "0", "0", "305", "309", "509", "500",
                               "400", "1700", "1740"], list(rows)
