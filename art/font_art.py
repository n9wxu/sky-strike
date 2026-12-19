# Sky Strike's text, rendered from a font: the text_N assets (one frame per character) and the
# logo, as assets.json's "font" entries describe them. Sizes are game units; UNIT px each.
import pathlib
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = pathlib.Path(__file__).resolve().parent
UNIT = 16
CAP_PER_EM = 0.72                  # Orbitron's cap height, as a fraction of its em
LOGO_TEXT = "SKY STRIKE"


def font(spec, cap_units):
    f = ImageFont.truetype(str(HERE / ".." / spec["file"]), round(cap_units * UNIT / CAP_PER_EM))
    f.set_variation_by_name(spec["weight"])
    return f


def cap_top(f):
    return f.getbbox("H")[1]


def advance_units(spec, ch):
    return font(spec, spec["cap"]).getlength(ch) / UNIT


def frame_px(asset):
    l, t, r, b = asset["overhang"]
    w, h = asset["box"]
    return (w + l + r) * UNIT, (h + t + b) * UNIT, l * UNIT, t * UNIT


def vertical_gradient(size, top, bottom, top_y, bottom_y):
    g = Image.new("RGB", size)
    d = ImageDraw.Draw(g)
    for y in range(size[1]):
        k = min(1, max(0, (y - top_y) / max(1, bottom_y - top_y)))
        d.line((0, y, size[0], y), fill=tuple(round(a + (b - a) * k) for a, b in zip(top, bottom)))
    return g


def grown(mask, px):
    return mask.filter(ImageFilter.MaxFilter(2 * px + 1)) if px > 0 else mask


def shifted(mask, dx, dy):
    out = Image.new("L", mask.size)
    out.paste(mask, (dx, dy))
    return out


# shadow, then outline, then the gradient face, stacked on a transparent frame
def styled(mask, face, outline_rgb, outline_px, shadow_rgba, shadow_px):
    w, h = mask.size
    out = Image.new("RGBA", (w, h))
    ring = grown(mask, outline_px)
    shadow = shifted(ring, shadow_px, shadow_px).point(lambda a: a * shadow_rgba[3] // 255)
    out.paste(Image.new("RGBA", (w, h), shadow_rgba[:3] + (255,)), mask=shadow)
    out.paste(Image.new("RGBA", (w, h), outline_rgb + (255,)), mask=ring)
    out.paste(face.convert("RGBA"), mask=mask)
    return out


def glyph_mask(asset, ch):
    spec = asset["font"]
    fw, fh, bx, by = frame_px(asset)
    f = font(spec, spec["cap"])
    cell_h = asset["box"][1] * UNIT
    cap_px = spec["cap"] * UNIT
    top = by + (cell_h - cap_px) / 2 - cap_top(f)
    mask = Image.new("L", (fw, fh))
    ImageDraw.Draw(mask).text((bx, top), ch, font=f, fill=255)
    return mask, by + (cell_h - cap_px) / 2, cap_px


def glyph(asset, frame):
    ch = asset["chars"][frame]
    mask, cap_y, cap_px = glyph_mask(asset, ch)
    face = vertical_gradient(mask.size, (255, 255, 255), (150, 150, 150), cap_y, cap_y + cap_px)
    outline = max(2, round(cap_px * 0.06))
    return styled(mask, face, (22, 22, 22), outline, (0, 0, 0, 170), max(2, round(cap_px * 0.07)))


def logo_mask(asset):
    spec = asset["font"]
    fw, fh, bx, by = frame_px(asset)
    f = font(spec, spec["cap"])
    box_w, box_h = (v * UNIT for v in asset["box"])
    x = bx + (box_w - f.getlength(LOGO_TEXT)) / 2
    y = by + (box_h - spec["cap"] * UNIT) / 2 - cap_top(f)
    mask = Image.new("L", (fw, fh))
    ImageDraw.Draw(mask).text((x, y), LOGO_TEXT, font=f, fill=255)
    return mask, by + (box_h - spec["cap"] * UNIT) / 2, spec["cap"] * UNIT


def logo_face(asset):
    mask, top, cap_px = logo_mask(asset)
    face = vertical_gradient(mask.size, (255, 250, 190), (235, 150, 20), top, top + cap_px)
    return styled(mask, face, (110, 50, 15), round(cap_px * 0.05), (0, 0, 0, 0), 0)


def logo_shadow(asset):
    mask, top, cap_px = logo_mask(asset)
    face = vertical_gradient(mask.size, (255, 140, 40), (190, 70, 20), top, top + cap_px)
    return styled(mask, face, (90, 35, 15), round(cap_px * 0.07), (0, 0, 0, 0), 0)


def render(name, asset, frame):
    if name == "logo_face": return logo_face(asset)
    if name == "logo_shadow": return logo_shadow(asset)
    return glyph(asset, frame)
