def test_sound(com):
    """Beep, a 100 x 10 ms tone and dial("123") are timed in emulated time
    between two program-written markers (B000:0F00); beep and tone block
    for their length, dial for the default DTMF duration. Then the five settings are queried, changed, queried,
    restored and queried."""
    m = com.m
    com.start("TSOUND")
    dur = {}
    for name in ("beep", "tone", "dial"):
        with m.perf.measure(watch=[("program", 0xB0F00, 0xB0F00)], timeout=30) as r:
            m.keys.press("enter")
        first, last, n = r.writes[0]
        assert n == 2, r.writes
        dur[name] = last - first
    rows = com.finish(check_begin=False, timeout=30)
    print("ms: " + " ".join(f"{k}={d * 1000:.1f}" for k, d in dur.items()))
    print("\n".join(list(rows)))
    assert 0.2 < dur["beep"] < 0.3, dur
    assert 0.99 < dur["tone"] < 1.02, dur
    assert 0.59 < dur["dial"] < 0.63, dur
    for w in range(5):
        f = [x for x in list(rows) if x.startswith(f"S{w} ")]
        assert len(f) == 1, list(rows)
        _, a, b, c, d, e = f[0].split()
        assert (b, c, d, e) == (a, str(int(a) ^ 1), str(int(a) ^ 1), a), f[0]
    s4 = [x for x in list(rows) if x.startswith("S4 ")][0].split()
    assert s4[1] == "29411", s4
