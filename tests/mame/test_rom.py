def test_rom_version(run_com):
    rows = run_com("TROMV")
    assert rows[0] == "R 5 1.072", list(rows)
    assert rows[1] == "C 5 1.", list(rows)
    assert rows[2] == "Z 5 78", list(rows)


def test_rom_int9_revector(run_com):
    rows = run_com("TROM9")
    assert rows[0] == "R9 1 1 0 0 1", list(rows)
