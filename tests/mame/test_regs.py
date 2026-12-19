import re

import pytest


def test_registers_preserved(run_com, variant):
    """DEF (callee-saves): SI/DI/BP/DS/SS survive every call. CC (-C-c -C-f,
    caller-saves): BP/DS/SS must survive, SI/DI changes are only counted."""
    rows = run_com("TREGS")
    m = re.match(rf"REGS {variant} N=(\d+) BAD=(\d+)(?: SIDI=(\d+))? ES=(\d+)", rows[0])
    assert m, list(rows)
    assert int(m[1]) == 18
    assert int(m[2]) == 0, list(rows)
    if variant == "CC":
        assert m[3] is not None


def test_es_preserved(run_com):
    rows = run_com("TREGS")
    es_funcs = [r for r in rows if r.startswith("ES ")]
    assert not es_funcs, es_funcs
