def test_rom_version(run_com):
    rows = run_com("TROMV")
    assert rows[0] == "R 5 1.072", list(rows)
    assert rows[1] == "C 5 1.", list(rows)
    assert rows[2] == "Z 5 78", list(rows)
    assert rows[3] == "B 5 1.072 5 1.", list(rows)


def test_rom_int9_revector(run_com):
    rows = run_com("TROM9")
    assert rows[0] == "R9 1 1 0 0 1", list(rows)


def test_rom_settings(run_com):
    """Each line: initial, set ret, query, restore ret, query (24h: ROM and
    CCM state 1 = card A: mapped and permanently enabled; 26h: initial,
    rets of setting 2, 1, 0, query)."""
    rows = run_com("TROMSET")
    assert rows[0] == "T 0 0 1 1 0 F 0 0 257 257 0", list(rows)
    assert rows[1] == "M 0 0 257 257 0 P 0 0 2 1 0", list(rows)
    assert rows[2] == "L 0 0 515 515 0 A 0", list(rows)
