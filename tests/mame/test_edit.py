def test_line_edit(com):
    com.start("TEDIT")
    com.snap(com.wait("First"), "edit1")
    com.m.keys.type_line("1.2.3.4")        # text + Enter
    com.snap(com.wait("Second"), "edit2")
    com.m.keys.type_line("123456")         # max length 4: overflow is dropped
    rows = com.finish()
    assert rows[0] == "V1 1.2.3.4 K 13", list(rows)
    assert rows[1] == "V2 1234 K 13", list(rows)


def test_line_edit_too_long(run_com):
    rows = run_com("TEDLIM")
    assert list(rows[:5]) == [
        "254 -2 keep", "254 -2 keep", "254 -2 keep",
        "512 -2 keep", "1000 -2 keep OK"], list(rows)


def test_line_edit_exact_limit(com):
    com.start("TEDMAX")
    com.snap(com.wait("Lim"), "edmax_a")
    com.key("enter")
    com.snap(com.wait("p" * 40), "edmax_b")
    com.key("enter")
    rows = com.finish()
    assert rows[0] == "A 13", list(rows)
    assert rows[1] == "B 13", list(rows)
