#!/usr/bin/env python3
"""Checks a sprite sheet and its atlas against docs/art/assets.json.

usage: tools/check_atlas.py ATLAS.json [ATLAS_HALF.json]
The second atlas, if given, must be the first at half the unit, frame for frame.
"""
import json, os, struct, sys, zlib

MANIFEST = os.path.join(os.path.dirname(__file__), "..", "docs", "art", "assets.json")
problems = []


def problem(msg):
    problems.append(msg)


# PNG decoding: 8-bit RGBA, non-interlaced only (PNG spec §9 filters)
def read_png(path):
    data = open(path, "rb").read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{path}: not a PNG")
    pos, idat, ihdr = 8, b"", None
    while pos < len(data):
        n, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + n]
        if kind == b"IHDR": ihdr = struct.unpack(">IIBBBBB", body)
        if kind == b"IDAT": idat += body
        pos += 12 + n
    w, h, depth, colour, _, _, interlace = ihdr
    if depth != 8 or colour != 6 or interlace:
        raise ValueError(f"{path}: must be 8-bit RGBA, not interlaced (depth {depth}, colour type {colour})")
    return w, h, unfilter(zlib.decompress(idat), w, h)


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    return a if pa <= pb and pa <= pc else b if pb <= pc else c


def unfilter(raw, w, h):
    stride, out, prev = w * 4, bytearray(), bytearray(w * 4)
    for y in range(h):
        f, line = raw[y * (stride + 1)], bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - 4] if i >= 4 else 0
            b, c = prev[i], prev[i - 4] if i >= 4 else 0
            line[i] = (line[i] + (0, a, b, (a + b) // 2, paeth(a, b, c))[f]) & 255
        out += line
        prev = line
    return out


class Sheet:
    def __init__(self, path):
        self.w, self.h, self.px = read_png(path)

    def alpha(self, x, y): return self.px[(y * self.w + x) * 4 + 3]
    def rgb(self, x, y): return self.px[(y * self.w + x) * 4:(y * self.w + x) * 4 + 3]

    def opaque(self, f):
        return [(x, y) for y in range(f["y"], f["y"] + f["h"]) for x in range(f["x"], f["x"] + f["w"]) if self.alpha(x, y)]


def gap_for(unit): return max(2, unit // 4)


def check_frames_share_a_canvas(name, frames):
    first = frames[0]
    for k, f in enumerate(frames):
        if (f["w"], f["h"], f["bx"], f["by"]) != (first["w"], first["h"], first["bx"], first["by"]):
            problem(f"{name}[{k}]: every frame of an asset needs the same w, h, bx, by")


def check_box_and_overhang(name, f, spec, unit):
    bw, bh = (v * unit for v in spec["box"])
    l, t, r, b = (v * unit for v in spec["overhang"])
    right, below = f["w"] - f["bx"] - bw, f["h"] - f["by"] - bh
    if min(f["bx"], f["by"], right, below) < 0:
        problem(f"{name}: the {spec['box']} unit box does not fit inside the {f['w']}x{f['h']} frame at ({f['bx']}, {f['by']})")
    if f["bx"] > l or f["by"] > t or right > r or below > b:
        problem(f"{name}: the frame reaches beyond the box further than the overhang {spec['overhang']} allows")
    for v in (bw, bh, f["bx"], f["by"]):
        if v != int(v): problem(f"{name}: box edges must land on whole pixels at unit {unit}")


def check_inside_sheet(name, f, sheet):
    if f["x"] < 0 or f["y"] < 0 or f["x"] + f["w"] > sheet.w or f["y"] + f["h"] > sheet.h:
        problem(f"{name}: frame at ({f['x']}, {f['y']}) runs off the {sheet.w}x{sheet.h} sheet")


def check_content(name, k, f, spec, sheet, unit):
    pts = sheet.opaque(f)
    if not pts:
        if not (k == 0 and spec.get("first_frame_may_be_empty")): problem(f"{name}[{k}]: frame is empty")
        return
    if spec.get("greyscale") and any(max(sheet.rgb(x, y)) - min(sheet.rgb(x, y)) > 3 for x, y in pts):
        problem(f"{name}[{k}]: must be greyscale (the game tints it)")
    if spec.get("fills_box"):
        x0, y0 = f["x"] + f["bx"], f["y"] + f["by"]
        bw, bh = (int(v * unit) for v in spec["box"])
        inside = [(x - x0, y - y0) for x, y in pts if x0 <= x < x0 + bw and y0 <= y < y0 + bh]
        if not inside or min(p[0] for p in inside) > unit or max(p[0] for p in inside) < bw - 1 - unit \
                or min(p[1] for p in inside) > unit or max(p[1] for p in inside) < bh - 1 - unit:
            problem(f"{name}[{k}]: the picture must fill its box to within one unit of each edge (it is what gets hit)")


def check_no_overlaps(rects, unit):
    g = gap_for(unit)
    rects.sort(key=lambda r: (r[1]["y"], r[1]["x"]))
    for i, (na, a) in enumerate(rects):
        for nb, b in rects[i + 1:]:
            if b["y"] >= a["y"] + a["h"] + g: break
            if a["x"] < b["x"] + b["w"] + g and b["x"] < a["x"] + a["w"] + g and a["y"] < b["y"] + b["h"] + g:
                problem(f"{na} and {nb}: frames closer than {g} px")


def check_space_between_is_clear(rects, sheet):
    covered = bytearray(sheet.w * sheet.h)
    for _, f in rects:
        for y in range(f["y"], f["y"] + f["h"]):
            covered[y * sheet.w + f["x"]:y * sheet.w + f["x"] + f["w"]] = b"\1" * f["w"]
    stray = sum(1 for i in range(sheet.w * sheet.h) if not covered[i] and sheet.px[i * 4 + 3])
    if stray: problem(f"{stray} non-transparent pixels lie outside every frame")


def check_atlas(path, manifest):
    atlas = json.load(open(path))
    unit = atlas.get("unit")
    if unit not in (8, 16): problem(f"{path}: unit must be 16 (or 8 for the half-size sheet)")
    sheet = Sheet(os.path.join(os.path.dirname(path), atlas["image"]))
    if [sheet.w, sheet.h] != atlas.get("size"): problem(f"{path}: size {atlas.get('size')} is not the image's {sheet.w}x{sheet.h}")
    if max(sheet.w, sheet.h) > 8192: problem("the sheet may be at most 8192 px on a side")
    assets, rects = atlas.get("assets", {}), []
    for name in manifest:
        if name not in assets: problem(f"{name}: missing")
    for name in assets:
        if name not in manifest: problem(f"{name}: not in assets.json")
    for name, spec in manifest.items():
        frames = assets.get(name, {}).get("frames", [])
        if not frames: continue
        if len(frames) != spec["frames"]: problem(f"{name}: {len(frames)} frames, needs {spec['frames']}")
        check_frames_share_a_canvas(name, frames)
        check_box_and_overhang(name, frames[0], spec, unit)
        for k, f in enumerate(frames):
            check_inside_sheet(f"{name}[{k}]", f, sheet)
            check_content(name, k, f, spec, sheet, unit)
            rects.append((f"{name}[{k}]", f))
    check_no_overlaps(rects, unit)
    check_space_between_is_clear(rects, sheet)
    return atlas


def check_half_size(full, half):
    if half["unit"] * 2 != full["unit"]: problem("the second atlas must have half the first's unit")
    for name, a in full["assets"].items():
        for k, (f, g) in enumerate(zip(a["frames"], half["assets"].get(name, {}).get("frames", []))):
            if (g["w"], g["h"], g["bx"], g["by"]) != (f["w"] // 2, f["h"] // 2, f["bx"] // 2, f["by"] // 2):
                problem(f"{name}[{k}]: the half-size frame is not exactly half")


def main():
    if len(sys.argv) not in (2, 3): sys.exit(__doc__)
    manifest = json.load(open(MANIFEST))["assets"]
    atlases = [check_atlas(p, manifest) for p in sys.argv[1:]]
    if len(atlases) == 2: check_half_size(*atlases)
    for p in problems: print(p)
    print(f"{len(problems)} problem(s)")
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
