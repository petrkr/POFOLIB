# SPDX-License-Identifier: MIT
"""Shared bitmap font loading for the font tools (stdlib only).

Supports BDF and PCF (optionally gzip-compressed).  Every font is normalised to a
fixed cell: all glyphs share one width/height and are positioned
relative to a common baseline.
"""

import gzip
import os
import re
import struct


class RawGlyph:
    """One glyph as stored in the font file."""

    def __init__(self, w, h, xoff, yoff, advance, rows):
        self.w = w              # bitmap width
        self.h = h              # bitmap height
        self.xoff = xoff        # left bearing (pixels right of origin)
        self.yoff = yoff        # bottom edge relative to baseline (up +)
        self.advance = advance  # device width
        self.rows = rows        # h ints, bit (w-1-x) = pixel x


class RawFont:
    def __init__(self, glyphs, ascent, descent, family=None, props=None):
        self.family = family
        self.props = props or {}  # XLFD / COPYRIGHT / NOTICE (str)
        self.glyphs = glyphs    # code -> RawGlyph
        self.ascent = ascent    # may be None
        self.descent = descent  # may be None


class Font:
    """Fixed-cell font. Glyph rows are ints, bit (cell_w-1-x) = pixel x."""

    def __init__(self, name, cell_w, cell_h, advance, glyphs,
                 ascent=None, family=None, props=None):
        self.family = family
        self.props = props or {}
        self.name = name
        self.cell_w = cell_w
        self.cell_h = cell_h
        self.advance = advance      # horizontal pen step when drawing
        self.glyphs = glyphs        # code -> list of cell_h ints
        self.ascent = ascent        # rows above baseline (or None)

    def pixel(self, code, x, y):
        g = self.glyphs.get(code)
        if g is None or not (0 <= x < self.cell_w and 0 <= y < self.cell_h):
            return 0
        return (g[y] >> (self.cell_w - 1 - x)) & 1

    def blank(self):
        return [0] * self.cell_h


# ---------------------------------------------------------------- BDF

def parse_bdf(text):
    glyphs = {}
    ascent = descent = None
    family = None
    props = {}
    fbb = None
    cur = None
    in_bitmap = False
    for line in text.splitlines():
        parts = line.split()
        if not parts:
            continue
        key = parts[0]
        if in_bitmap:
            if key == "ENDCHAR":
                in_bitmap = False
                code, bbx, dw, rows = cur
                if code >= 0 and bbx is not None:
                    w, h, xo, yo = bbx
                    glyphs[code] = RawGlyph(w, h, xo, yo,
                                            dw if dw is not None else w,
                                            rows[:h])
            else:
                nbits = len(key) * 4
                v = int(key, 16)
                w = cur[1][0]
                cur[3].append(v >> (nbits - w) if nbits >= w
                              else v << (w - nbits))
            continue
        if key in ("FONT", "COPYRIGHT", "NOTICE"):
            props["XLFD" if key == "FONT" else key] = \
                line.split(None, 1)[1].strip().strip('"')
        if key == "FONTBOUNDINGBOX":
            fbb = tuple(int(p) for p in parts[1:5])
        elif key == "FONT_ASCENT":
            ascent = int(parts[1])
        elif key == "FAMILY_NAME":
            family = line.split(None, 1)[1].strip().strip('"')
        elif key == "FONT_DESCENT":
            descent = int(parts[1])
        elif key == "STARTCHAR":
            cur = [-1, None, None, []]
        elif key == "ENCODING" and cur is not None:
            cur[0] = int(parts[1])
        elif key == "DWIDTH" and cur is not None:
            cur[2] = int(parts[1])
        elif key == "BBX" and cur is not None:
            cur[1] = tuple(int(p) for p in parts[1:5])
        elif key == "BITMAP" and cur is not None:
            in_bitmap = True
    if ascent is None and fbb:
        ascent = fbb[1] + fbb[3]
        descent = -fbb[3]
    return RawFont(glyphs, ascent, descent, family, props)


# ---------------------------------------------------------------- PCF

PCF_PROPERTIES = 1 << 0
PCF_ACCELERATORS = 1 << 1
PCF_METRICS = 1 << 2
PCF_BITMAPS = 1 << 3
PCF_BDF_ENCODINGS = 1 << 5
PCF_BDF_ACCELERATORS = 1 << 8


def parse_pcf(data):
    if data[:4] != b"\x01fcp":
        raise ValueError("not a PCF file")
    ntab = struct.unpack_from("<I", data, 4)[0]
    toc = {}
    for i in range(ntab):
        t, fmt, size, off = struct.unpack_from("<IIII", data, 8 + 16 * i)
        toc[t] = (fmt, size, off)

    def bo(fmt):
        return ">" if fmt & 4 else "<"

    # metrics
    fmt, _, off = toc[PCF_METRICS]
    e = bo(fmt)
    metrics = []
    if fmt & 0x100:
        n = struct.unpack_from(e + "H", data, off + 4)[0]
        p = off + 6
        for _ in range(n):
            lsb, rsb, wd, asc, dsc = (b - 0x80 for b in data[p:p + 5])
            metrics.append((lsb, rsb, wd, asc, dsc))
            p += 5
    else:
        n = struct.unpack_from(e + "i", data, off + 4)[0]
        p = off + 8
        for _ in range(n):
            lsb, rsb, wd, asc, dsc, _a = struct.unpack_from(e + "6h",
                                                            data, p)
            metrics.append((lsb, rsb, wd, asc, dsc))
            p += 12

    # bitmaps
    fmt, _, off = toc[PCF_BITMAPS]
    e = bo(fmt)
    n = struct.unpack_from(e + "i", data, off + 4)[0]
    offs = struct.unpack_from(e + "%di" % n, data, off + 8)
    base = off + 8 + 4 * n + 16
    pad = 1 << (fmt & 3)
    unit = 1 << ((fmt >> 4) & 3)
    msb_bits = bool(fmt & 8)
    byteorder = "big" if fmt & 4 else "little"

    bitmaps = []
    for i in range(n):
        lsb, rsb, wd, asc, dsc = metrics[i]
        w, h = rsb - lsb, asc + dsc
        stride = ((w + 8 * pad - 1) // (8 * pad)) * pad
        rows = []
        for r in range(h):
            rb = data[base + offs[i] + r * stride:
                      base + offs[i] + (r + 1) * stride]
            pix = []
            for u in range(0, stride, unit):
                v = int.from_bytes(rb[u:u + unit], byteorder)
                ub = unit * 8
                for k in range(ub):
                    pix.append((v >> (ub - 1 - k)) & 1 if msb_bits
                               else (v >> k) & 1)
            val = 0
            for x in range(w):
                val = (val << 1) | pix[x]
            rows.append(val)
        bitmaps.append(rows)

    # encodings
    fmt, _, off = toc[PCF_BDF_ENCODINGS]
    e = bo(fmt)
    min2, max2, min1, max1, _dflt = struct.unpack_from(e + "5h", data,
                                                        off + 4)
    cnt = (max2 - min2 + 1) * (max1 - min1 + 1)
    idx = struct.unpack_from(e + "%dH" % cnt, data, off + 14)
    glyphs = {}
    for b1 in range(min1, max1 + 1):
        for b2 in range(min2, max2 + 1):
            gi = idx[(b1 - min1) * (max2 - min2 + 1) + (b2 - min2)]
            if gi == 0xFFFF or gi >= n:
                continue
            lsb, rsb, wd, asc, dsc = metrics[gi]
            glyphs[(b1 << 8) | b2] = RawGlyph(rsb - lsb, asc + dsc, lsb,
                                              -dsc, wd, bitmaps[gi])

    ascent = descent = None
    t = PCF_BDF_ACCELERATORS if PCF_BDF_ACCELERATORS in toc \
        else PCF_ACCELERATORS
    if t in toc:
        fmt, _, off = toc[t]
        ascent, descent = struct.unpack_from(bo(fmt) + "2i", data, off + 12)
    family = None
    pr = {}
    if PCF_PROPERTIES in toc:
        fmt, _, off = toc[PCF_PROPERTIES]
        e = bo(fmt)
        nprops = struct.unpack_from(e + "i", data, off + 4)[0]
        props = [struct.unpack_from(e + "iBi", data, off + 8 + 9 * i)
                 for i in range(nprops)]
        soff = off + 8 + 9 * nprops
        soff += (4 - soff % 4) % 4
        sbase = soff + 4

        def cstr(o):
            end = data.index(b"\0", sbase + o)
            return data[sbase + o:end].decode("latin-1")
        for no, isstr, val in props:
            if not isstr:
                continue
            k = cstr(no)
            if k == "FAMILY_NAME":
                family = cstr(val)
            elif k in ("FONT", "COPYRIGHT", "NOTICE"):
                pr["XLFD" if k == "FONT" else k] = cstr(val)
    return RawFont(glyphs, ascent, descent, family, pr)


# ---------------------------------------------------------- cell fit

def fit_cell(name, raw, first, last):
    """Place glyphs first..last into one fixed cell (baseline aligned)."""
    codes = [c for c in range(first, last + 1) if c in raw.glyphs]
    if not codes:
        raise ValueError("no glyphs in range %d..%d" % (first, last))
    ink = [raw.glyphs[c] for c in codes if raw.glyphs[c].w and
           raw.glyphs[c].h]
    ascent = raw.ascent if raw.ascent is not None else 0
    descent = raw.descent if raw.descent is not None else 0
    for g in ink:
        ascent = max(ascent, g.yoff + g.h)
        descent = max(descent, -g.yoff)
    min_x = min([0] + [g.xoff for g in ink])
    right = max([raw.glyphs[c].advance for c in codes] +
                [g.xoff + g.w for g in ink])
    cell_w = right - min_x
    cell_h = ascent + descent
    glyphs = {}
    for c in range(first, last + 1):
        rows = [0] * cell_h
        g = raw.glyphs.get(c)
        if g is not None:
            top = ascent - (g.yoff + g.h)
            shift = cell_w - (g.xoff - min_x) - g.w
            for i, r in enumerate(g.rows):
                rows[top + i] |= r << shift
        glyphs[c] = rows
    return Font(name, cell_w, cell_h, cell_w, glyphs, ascent, raw.family,
                raw.props)


def load_font(path, first=32, last=126):
    with open(path, "rb") as f:
        data = f.read()
    if data[:2] == b"\x1f\x8b":
        data = gzip.decompress(data)
    name = os.path.basename(path)
    for suf in (".gz", ".pcf", ".bdf"):
        if name.endswith(suf):
            name = name[:-len(suf)]
    if data[:4] == b"\x01fcp":
        raw = parse_pcf(data)
    else:
        raw = parse_bdf(data.decode("latin-1"))
    return fit_cell(name, raw, first, last)
