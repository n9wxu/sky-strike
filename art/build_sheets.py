#!/usr/bin/env python3
"""Builds Sky Strike's sprite sheets from art/atlas_art.py.

usage: art/build_sheets.py SHEET_DIR PREVIEW.png C_DIR
Writes sky_strike_u16.{png,json} and sky_strike_u8.{png,json} in SHEET_DIR, in the
format of docs/art/sprite-sheet-brief.md, and the same atlases as C for the game:
art.h and art_atlas.c in C_DIR. Needs Pillow and rsvg-convert (librsvg).
"""
import concurrent.futures, json, pathlib, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFont, PngImagePlugin

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import atlas_art as art
import font_art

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
    if "font" in SPEC[name]: return (name, f), checked(name, f, font_art.render(name, SPEC[name], f))
    svg = workdir / f"{name}_{f:02}.svg"
    png = svg.with_suffix(".png")
    svg.write_text(frame_svg(name, f))
    subprocess.run(["rsvg-convert", "-o", str(png), str(svg)], check=True)
    return (name, f), checked(name, f, Image.open(png).convert("RGBA"))


def checked(name, f, im):
    fw, fh = frame_size(SPEC[name])
    if im.size != (fw * UNIT, fh * UNIT):
        raise ValueError(f"{name}[{f}]: rendered {im.size}, needs {(fw * UNIT, fh * UNIT)}")
    return im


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


def enum_name(asset):
    return "ART_" + asset.upper()


def c_header():
    names = ",\n    ".join(enum_name(n) for n in SPEC)
    return f"""// Generated by art/build_sheets.py (make art) from docs/art/assets.json: do not edit.
#pragma once
#include <stddef.h>
#include <stdint.h>

enum {{
    {names},
    ART_COUNT
}};

typedef struct {{ uint16_t x, y, w, h; }} art_rect_t;      // a frame in a sheet, in pixels
typedef struct {{
    float box_w, box_h;          // what gets hit, in game units
    float left, top;             // how far the frame reaches left of and above the box, in units
    float at_x, at_y;            // an attached asset: where its box goes on its parent's box, in units
    uint16_t frames, first;      // its frames are ART_FRAMES_Un[first .. first + frames - 1]
}} art_asset_t;

extern const art_asset_t ART_ASSETS[ART_COUNT];
extern const art_rect_t ART_FRAMES_U16[], ART_FRAMES_U8[];
extern const unsigned char ART_SHEET_U16[], ART_SHEET_U8[];      // the PNGs (art_sheets.c)
extern const size_t ART_SHEET_U16_SIZE, ART_SHEET_U8_SIZE;

#define ART_FONT_CHARS {json.dumps(SPEC["text_1"]["chars"])}
#define ART_TEXT_SIZES 3                                        // ART_TEXT_1 .. ART_TEXT_3
extern const float ART_TEXT_ADVANCE[ART_TEXT_SIZES][{len(SPEC["text_1"]["chars"])}];   // game units, by ART_FONT_CHARS
"""


def c_frames(atlas):
    return ",\n    ".join(f"{{{f['x']}, {f['y']}, {f['w']}, {f['h']}}}" for n in SPEC for f in atlas["assets"][n]["frames"])


def c_advances():
    rows = []
    for size in (1, 2, 3):
        spec = SPEC[f"text_{size}"]
        rows.append("{" + ", ".join(f"{font_art.advance_units(spec['font'], c):.3f}f" for c in spec["chars"]) + "}")
    return ",\n    ".join(rows)


def c_tables(u16, u8):
    first, rows = 0, []
    for n, s in SPEC.items():
        l, t, _, _ = s["overhang"]
        ax, ay = s.get("attach", {}).get("at", (0, 0))
        rows.append(f"[{enum_name(n)}] = {{{s['box'][0]}, {s['box'][1]}, {l}, {t}, {ax}, {ay}, {s['frames']}, {first}}}")
        first += s["frames"]
    assets = ",\n    ".join(rows)
    return f"""// Generated by art/build_sheets.py (make art) from docs/art/assets.json: do not edit.
#include "art.h"

const art_asset_t ART_ASSETS[ART_COUNT] = {{
    {assets},
}};

const float ART_TEXT_ADVANCE[ART_TEXT_SIZES][{len(SPEC["text_1"]["chars"])}] = {{
    {c_advances()},
}};

const art_rect_t ART_FRAMES_U16[] = {{
    {c_frames(u16)},
}};

const art_rect_t ART_FRAMES_U8[] = {{
    {c_frames(u8)},
}};
"""


def write_c(cdir, u16, u8):
    (cdir / "art.h").write_text(c_header())
    (cdir / "art_atlas.c").write_text(c_tables(u16, u8))


def main():
    if len(sys.argv) != 4: sys.exit(__doc__)
    outdir, preview, cdir = (pathlib.Path(a) for a in sys.argv[1:])
    outdir.mkdir(parents=True, exist_ok=True)
    images = render_all()
    place, height = pack(images)
    _, u16 = write_sheet(outdir, 16, images, place, height)
    sheet8, u8 = write_sheet(outdir, 8, images, place, height)
    write_preview(preview, sheet8, u8)
    write_c(cdir, u16, u8)
    print(f"{len(images)} frames, sheet {SHEET_W}x{height} at unit 16")


if __name__ == "__main__":
    main()
