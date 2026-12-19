#!/usr/bin/env python3
"""Builds Sky Strike's sprite sheets from art/atlas_art.py.

usage: art/build_sheets.py SHEET_DIR PREVIEW.png
Writes sky_strike_u16.{png,json} and sky_strike_u8.{png,json} in SHEET_DIR, in the
format of docs/art/sprite-sheet-brief.md. Needs Pillow and rsvg-convert (librsvg).
"""
import concurrent.futures, json, pathlib, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFont, PngImagePlugin

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import atlas_art as art

SPEC = json.loads((HERE / ".." / "docs" / "art" / "assets.json").read_text())["assets"]
UNIT = 16
GAP = 4
SHEET_W = 4096


def frame_size(spec):
    l, t, r, b = spec["overhang"]
    w, h = spec["box"]
    return w + l + r, h + t + b


def frame_svg(name, f):
    spec = SPEC[name]
    l, t, _, _ = spec["overhang"]
    fw, fh = frame_size(spec)
    draw = getattr(art, name)
    body, defs = draw(f) if spec["frames"] > 1 else draw()
    return art.svg(fw, fh, body, defs, f"{-l} {-t} {fw} {fh}")


def rasterize(name, f, workdir):
    svg = workdir / f"{name}_{f:02}.svg"
    png = svg.with_suffix(".png")
    svg.write_text(frame_svg(name, f))
    subprocess.run(["rsvg-convert", "-o", str(png), str(svg)], check=True)
    im = Image.open(png).convert("RGBA")
    fw, fh = frame_size(SPEC[name])
    if im.size != (fw * UNIT, fh * UNIT):
        raise ValueError(f"{name}[{f}]: rendered {im.size}, needs {(fw * UNIT, fh * UNIT)}")
    return (name, f), im


def all_frames():
    return [(n, f) for n, s in SPEC.items() for f in range(s["frames"])]


def render_all():
    with tempfile.TemporaryDirectory() as tmp, concurrent.futures.ThreadPoolExecutor(8) as pool:
        return dict(pool.map(lambda nf: rasterize(*nf, pathlib.Path(tmp)), all_frames()))


# shelf packing, tallest first, into the shelf that leaves the least room
def pack(images):
    shelves, place, next_y = [], {}, GAP
    for key in sorted(images, key=lambda k: (-images[k].height, -images[k].width, k)):
        w, h = images[key].size
        fits = [(SHEET_W - s["x"] - w, i) for i, s in enumerate(shelves) if s["h"] >= h and s["x"] + w + GAP <= SHEET_W]
        if fits:
            shelf = shelves[min(fits)[1]]
        else:
            shelf = {"y": next_y, "h": h, "x": GAP}
            shelves.append(shelf)
            next_y += h + GAP
        place[key] = (shelf["x"], shelf["y"])
        shelf["x"] += w + GAP
    return place, (next_y + 15) // 16 * 16


def half_size(im):
    return im.resize((im.width // 2, im.height // 2), Image.Resampling.LANCZOS)


def srgb():
    info = PngImagePlugin.PngInfo()
    info.add(b"sRGB", b"\0")
    return info


def write_sheet(outdir, unit, images, place, height):
    shrink = UNIT // unit
    name = f"sky_strike_u{unit}.png"
    sheet = Image.new("RGBA", (SHEET_W // shrink, height // shrink))
    atlas = {"unit": unit, "image": name, "size": list(sheet.size), "assets": {}}
    for n, spec in SPEC.items():
        l, t, _, _ = spec["overhang"]
        frames = atlas["assets"].setdefault(n, {"frames": []})["frames"]
        for f in range(spec["frames"]):
            im = images[n, f] if shrink == 1 else half_size(images[n, f])
            x, y = (v // shrink for v in place[n, f])
            sheet.paste(im, (x, y))
            frames.append({"x": x, "y": y, "w": im.width, "h": im.height, "bx": l * unit, "by": t * unit})
    sheet.save(outdir / name, pnginfo=srgb(), compress_level=9)
    (outdir / f"sky_strike_u{unit}.json").write_text(json.dumps(atlas, indent=1) + "\n")
    return sheet, atlas


def frame_label(name, k):
    if name != "font": return str(k)
    c = SPEC["font"]["chars"][k]
    return f"{k} {'SP' if c == ' ' else c}"


def write_preview(path, sheet, atlas):
    left, gap, rows, y, width = 320, 9, [], 100, 0
    order = sorted(SPEC, key=lambda n: list(dict.fromkeys(s["group"] for s in SPEC.values())).index(SPEC[n]["group"]))
    group = None
    for n in order:
        if SPEC[n]["group"] != group:
            group = SPEC[n]["group"]
            rows.append(("group", group, y))
            y += 45
        f0 = atlas["assets"][n]["frames"][0]
        rows.append(("asset", n, y))
        width = max(width, left + len(atlas["assets"][n]["frames"]) * (f0["w"] + gap) + 32)
        y += max(f0["h"] + 25, 50) + 16
    im = Image.new("RGB", (max(width, 1600), y + 25), (0, 0, 30))
    d = ImageDraw.Draw(im)
    big, mid, small = (ImageFont.load_default(size=s) for s in (40, 22, 14))
    d.text((24, 16), "SKY STRIKE  sprite sheet", font=big, fill="#ffd955")
    d.text((24, 66), f"{len(SPEC)} assets, {sum(s['frames'] for s in SPEC.values())} frames, unit 8 (1080p)", font=small, fill="#9fc9e3")
    for kind, what, ry in rows:
        if kind == "group":
            d.line((24, ry, im.width - 24, ry), fill="#30486b", width=2)
            d.text((24, ry + 8), what.upper().replace("_", " "), font=mid, fill="#5cdef5")
            continue
        spec, frames = SPEC[what], atlas["assets"][what]["frames"]
        d.text((24, ry + 3), what, font=small, fill="#e7f0f8")
        d.text((24, ry + 22), f"{spec['box'][0]}x{spec['box'][1]} units, {len(frames)} frames", font=small, fill="#99b0cd")
        for k, f in enumerate(frames):
            pic = sheet.crop((f["x"], f["y"], f["x"] + f["w"], f["y"] + f["h"]))
            x = left + k * (f["w"] + gap)
            im.paste(pic, (x, ry), pic)
            if len(frames) > 1: d.text((x, ry + f["h"] + 2), frame_label(what, k), font=small, fill="#8ca2bd")
    im.save(path, pnginfo=srgb(), optimize=True)


def main():
    if len(sys.argv) != 3: sys.exit(__doc__)
    outdir, preview = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    outdir.mkdir(parents=True, exist_ok=True)
    images = render_all()
    place, height = pack(images)
    write_sheet(outdir, 16, images, place, height)
    write_preview(preview, *write_sheet(outdir, 8, images, place, height))
    print(f"{len(images)} frames, sheet {SHEET_W}x{height} at unit 16")


if __name__ == "__main__":
    main()
