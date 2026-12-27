import os


def test_rom_register_probe(com, run_dir):
    """Raw INT 60h/61h calls: which of SI DI BP DS ES SS does the ROM change
    (inputs: DI sentinel 0xD1D1 or 0xFFFF, SI sentinel or a real pointer)?
    Columns of "<call>:<SI><DI><BP><DS><ES><SS>": '=' unchanged, '*' changed."""
    com.start("TPROBE")
    com.snap(com.wait("Oops"), "error")
    com.key("enter")
    com.snap(com.wait("Two"), "menu")
    com.key("esc")
    com.snap(com.wait("Edit"), "edit")
    com.key("enter")
    rows = com.finish()
    table = dict(t.split(":") for r in rows for t in r.split())
    with open(os.path.join(com.artifacts.dir, "probe.txt"), "w") as f:
        f.write("call:SI DI BP DS ES SS\n")
        for k, v in table.items():
            f.write(f"{k}:{' '.join(v)}\n")
    assert set(table) == {"08s", "08r", "09", "10", "12", "14", "0F", "61F", "61D", "61E", "61e", "01"}
    for name, flags in table.items():
        assert flags == "======", f"{name}: {flags} (SI DI BP DS ES SS)"
