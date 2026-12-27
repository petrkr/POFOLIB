def test_screen_mode_and_size(com):
    """Each mode reads back after set, the previous mode is returned;
    logical size 8x40 in Normal, 25x80 in Static/Tracked PC; an invalid
    mode returns -1 and changes nothing. Switching back to 40x8 may
    clear the screen (BEGIN gone), hence check_begin=False."""
    com.start("TSMODE")
    rows = com.finish(check_begin=False)
    out = " ".join(rows).split()
    i = out.index("I")
    got = out[i:]
    assert got[:12] == ["I", "0", "1", "8x40", "S", "1", "0", "25x80",
                        "T", "0", "2", "25x80"], list(rows)
    # Graphics: AH=0Dh still reports the 25x80 text size
    assert got[12:16] == ["G", "2", "128", "25x80"], list(rows)
    assert got[16:] == ["N", "128", "1", "8x40", "X", "-1", "1"], list(rows)
