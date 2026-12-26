def test_line_edit(com):
    com.start("TEDIT")
    com.snap(com.wait("First"), "edit1")
    com.m.keys.type_line("1.2.3.4")        # text + Enter
    com.snap(com.wait("Second"), "edit2")
    com.m.keys.type_line("123456")         # max length 4: overflow is dropped
    rows = com.finish()
    assert rows[0] == "V1 1.2.3.4 K 13", list(rows)
    assert rows[1] == "V2 1234 K 13", list(rows)
