def test_screen(run_com):
    rows = run_com("TSCREEN", check_begin=False)   # clears the screen itself
    assert rows[0][0] == "A" and rows[0][39] == "Z"
    assert rows[1][10:13] == "MID"
    assert rows[2][5:13] == "abcdefgh"      # restored after XXXXXXXX
    assert rows[3][5:13] == "ijklmnop"      # restored after YYYYYYYY
    assert rows[4].startswith("SAVE_OK CUR"), rows[4]
    initial, c1, c2, c3 = [int(x) for x in rows[4].split()[2:]]
    # set_cursor_mode returns the previous mode; 7 is invalid
    assert initial in (0, 1, 2)
    assert (c1, c2, c3) == (1, 2, -1)
