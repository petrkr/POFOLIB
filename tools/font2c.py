#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Convert a BDF/PCF bitmap font to PFF1 (binary file and/or C array).

  font2c.py FONT -o OUT [-o OUT ...] [--first 32] [--last 126]
            [--pitch N] [--title TEXT] [--name SYMBOL] [--lib]

The output format follows the extension of each -o path: .pff = binary
PFF1, .c = unsigned char array, .h = "extern unsigned char NAME[];"
declaration. --lib writes library-style .c files (SPDX line, source
font description, regeneration command, no #include).

The PFF1 byte layout is documented in include/pofo_gfx.h. Only the
row-major layout (1) is written: cell width <= 8, one byte per glyph
row, leftmost pixel = bit 7.
"""

import argparse
import os
import shlex
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fontlib  # noqa: E402

MAGIC = b"PFF1"
HDR_SIZE = 27   # 4 magic + 1 hdrsize + 6 fields + 16 name
LAYOUT_ROW = 1


def pack_row(font, first, last):
    out = bytearray()
    for c in range(first, last + 1):
        for y in range(font.cell_h):
            v = 0
            for x in range(font.cell_w):
                v |= font.pixel(c, x, y) << (7 - x)
            out.append(v)
    return bytes(out)


def build_pff(font, first, last, pitch, title):
    name = title.encode("latin-1")[:15].ljust(16, b"\0")
    hdr = MAGIC + bytes([HDR_SIZE, font.cell_w, font.cell_h, first, last,
                         LAYOUT_ROW, pitch]) + name
    assert len(hdr) == HDR_SIZE
    return hdr + pack_row(font, first, last)


def c_array(name, data):
    lines = ["    " + ",".join("0x%02X" % b for b in data[i:i + 16])
             for i in range(0, len(data), 16)]
    return "unsigned char %s[] = {\n%s\n};\n" % (name, ",\n".join(lines))


def lib_comment(font, a, title, pitch, data):
    groups = ["python3 tools/font2c.py " + shlex.quote(a.font)]
    if a.pitch:
        groups.append("--pitch %d" % a.pitch)
    if a.title:
        groups.append("--title " + shlex.quote(a.title))
    groups.append("--first %d --last %d" % (a.first, a.last))
    groups.append("--name " + a.name + " --lib")
    groups.append(" ".join("-o " + shlex.quote(o) for o in a.out
                           if o.lower().endswith(".c")))
    cmd = (" \\\n       ").join(groups)
    out = ["/* SPDX-License-Identifier: MIT */",
           "/* PFF1 font \"%s\", %dx%d cell, chars %d..%d, pitch %d, "
           "%d bytes." % (title, font.cell_w, font.cell_h, a.first, a.last,
                          pitch, len(data)),
           "   Source: %s" % os.path.basename(a.font)]
    for key, label in (("XLFD", "XLFD"), ("COPYRIGHT", "Copyright"),
                       ("NOTICE", "Notice")):
        if key in font.props:
            out.append("   %s: %s" % (label, font.props[key]))
    out.append("   Regenerate (from the repository root):")
    out.append("     " + cmd + " */")
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.
                                 RawDescriptionHelpFormatter)
    ap.add_argument("font", help="BDF/PCF/PCF.GZ file")
    ap.add_argument("-o", "--out", action="append", default=[],
                    metavar="PATH", help=".pff, .c or .h output "
                    "(repeatable)")
    ap.add_argument("--first", type=int, default=32)
    ap.add_argument("--last", type=int, default=126)
    ap.add_argument("--pitch", type=int, help="line pitch (default: cell "
                    "height)")
    ap.add_argument("--title", help="display name, max 15 chars (default: "
                    "FAMILY_NAME + cell size)")
    ap.add_argument("--name", default="pofo_font",
                    help="C symbol (default pofo_font)")
    ap.add_argument("--lib", action="store_true",
                    help="library-style .c output (no #include)")
    a = ap.parse_args()
    if not a.out:
        ap.error("need at least one -o output")
    for o in a.out:
        if os.path.splitext(o)[1].lower() not in (".pff", ".c", ".h"):
            ap.error("unknown output extension: %s" % o)

    font = fontlib.load_font(a.font, a.first, a.last)
    if font.cell_w > 8:
        ap.error("cell width %d > 8" % font.cell_w)
    if a.last > 255 or a.first > a.last:
        ap.error("bad character range")
    pitch = a.pitch or font.cell_h
    title = a.title or "%s %dx%d" % (font.family or font.name,
                                     font.cell_w, font.cell_h)
    data = build_pff(font, a.first, a.last, pitch, title)

    for o in a.out:
        ext = os.path.splitext(o)[1].lower()
        if ext == ".pff":
            with open(o, "wb") as f:
                f.write(data)
        elif ext == ".h":
            guard = "".join(ch if ch.isalnum() else "_"
                            for ch in os.path.basename(o).upper())
            with open(o, "w") as f:
                f.write("#ifndef %s\n#define %s\n\nextern unsigned char "
                        "%s[];\n\n#endif\n" % (guard, guard, a.name))
        else:
            with open(o, "w") as f:
                if a.lib:
                    f.write(lib_comment(font, a, title, pitch, data))
                    f.write("\n")
                else:
                    f.write('#include "%s.h"\n\n'
                            % os.path.splitext(os.path.basename(o))[0])
                f.write(c_array(a.name, data))
    print("%s: \"%s\" cell %dx%d pitch %d, %d glyphs, %d bytes"
          % (font.name, title, font.cell_w, font.cell_h, pitch,
             a.last - a.first + 1, len(data)))


if __name__ == "__main__":
    main()
