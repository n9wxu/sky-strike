# Sprite sheet brief: Sky Strike at full resolution

You are making every graphic for **Sky Strike**, a side-scrolling 2D bomber game, as one sprite
sheet with an atlas that the game will load. Today the game draws at 480x270 and scales that up.
It is moving to drawing at the host display's own resolution (1920x1080 up to 3840x2160), and
your art is what it will draw.

## What you have

All of these are in `docs/art/` of the repository, except the checker:

- `assets.json`: **the list of every asset you must draw.** It gives each asset's name, box,
  frame count, overhang, animation and notes. It is the specification: where this brief and
  `assets.json` disagree, `assets.json` wins.
- `reference/`: how every graphic looks in the game now, at 8 px per unit, plus full screens
  at 480x270 (`screen_*.png`). Use these for shape, proportion, facing and colour. Do not trace
  them.
- `tools/check_atlas.py`: checks your sheet against `assets.json`. Your work is finished only
  when it reports `0 problem(s)`.

## Units and resolution

- The game world is **240 x 135 units**, and every size in `assets.json` is in units.
- **Draw at 16 px per unit.** That is the 4K scale (2160 / 135 = 16). For example, the ship's
  18x7-unit box is 288x112 px.
- Also deliver a **half-size sheet at 8 px per unit** (the 1080p scale), made by downscaling the
  16 px art. Each frame must be exactly half the size of its 16 px original, with its box offset
  also exactly half. The game scales to every other resolution itself.

## The box: what gets hit

Each asset has a **box**: its rectangle in the game. Collisions use the box, so the box must
not change. Your picture must fill its box, reaching within one unit of each edge (the checker
tests this wherever `fills_box` is set).

A frame may be larger than its box, for glows, flames, smoke trails or tufts of grass, but
only by up to the asset's **overhang** in units: `[left, top, right, bottom]`.

Some assets are **attached** to another asset (`attach`). These are drawn on top of the other
one. Their box goes at `at` (in units) relative to the other asset's box top-left: the ship's
exhaust and bomb-bay doors, the shield, missile flames, the launch pad and the fuel bar.

## Style

- **Original art.** It must be your own design. Do not copy or imitate the art of any existing
  game.
- **Detailed, but readable.** Draw a crisp, hand-drawn 2D look at full resolution, not chunky
  pixel art scaled up. Use clean dark outlines (about 2–3 px at 16 px/unit), shading lit from
  the top-left, and modest highlights.
- **It must read at 1080p.** Every object still has to read instantly after downscaling to
  8 px/unit, in the middle of fast play. Keep the silhouettes bold, and keep the detail inside
  them.
- **Night setting.** The sky is a dark navy gradient, nearly black at the top, with stars. The
  ground is a strip coloured for each mission; `assets.json` gives the colours. Keep the
  palette saturated and arcade-bright against the dark sky. The references show today's colours.
- **Colour roles.** These carry meaning and must stay:
  - The player ship is white/grey with cyan.
  - Enemy aircraft are cool greys and blues.
  - The supply plane is friendly purple.
  - Enemy bullets are magenta; flak is red-white.
  - Fire is orange and yellow.
  - The shield is cyan.
- **Facing.** Keep the facing of the references, which the notes in `assets.json` also state:
  - The ship and the two big tanks face right.
  - The jets, bombers, supply plane and small tanks face left.
  - The game never mirrors a sprite.
- **Side view.** Everything is seen from the side, lit the same way, and looks like one game.

## Animation

Frame counts and timing are in each asset's `anim`. Times are ticks, 30 to a second. There are
two kinds:

- **Played over time**, such as the propellers, exhaust, the radar dish and explosions. Make
  these loop seamlessly unless `anim` says "once".
- **Chosen by the game**, such as bomb and missile headings, bay-door opening, damage stages,
  fire intensity and tank treads. Each frame is one state; they need not loop.

Rotated assets (`bomb`, `guided_missile`, `guided_missile_flame`) turn about their box centre.
Draw each heading properly, with the lighting kept from the top-left, rather than rotating one
picture.

The game handles some things itself, so do not draw them:
- the white flash when something is hit
- tinting of the greyscale assets
- the sky gradient
- squeezing the logo as it spins

## Greyscale assets

The assets marked `greyscale` are the particles and `fuel_fill` (and the text, which is not
drawn: see below). Draw them in grey to white only; the game colours them. Their alpha carries
the shape.

## Text

Don't draw the text or the logo. `text_1`, `text_2`, `text_3`, `logo_face` and `logo_shadow`
carry a `font` entry, and `art/font_art.py` renders them from that font (Orbitron Black, in
`art/fonts/`, under the SIL Open Font License):

- `text_N` has one frame per character, in the order of its `chars` string, for text drawn at
  scale N. The face is white to grey with a dark outline and shadow; the game tints it.
- `logo_face` and `logo_shadow` together make the title "SKY STRIKE". The face is gold, and
  the shadow is orange, offset down-right.

## What to deliver

In one folder:

| File | What |
|---|---|
| `sky_strike_u16.png` | the sheet at 16 px per unit |
| `sky_strike_u16.json` | its atlas |
| `sky_strike_u8.png` | the sheet at 8 px per unit |
| `sky_strike_u8.json` | its atlas |
| `preview.png` | every asset on the dark sky colour (RGB 0, 0, 30), labelled with its name, all frames in a row; for people to review, not loaded by the game |

**Sheet image rules:**
- 8-bit RGBA PNG, sRGB, straight (not premultiplied) alpha, not interlaced.
- At most 8192 px on a side.
- Transparent everywhere outside the frames.
- At least 4 px between frames at unit 16, and 2 px at unit 8.
- No frame is rotated or trimmed in the sheet.
- Every frame of an asset has the same size and box offset.

**Atlas format:**

```json
{
  "unit": 16,
  "image": "sky_strike_u16.png",
  "size": [4096, 4096],
  "assets": {
    "jet": { "frames": [ {"x": 0, "y": 0, "w": 272, "h": 112, "bx": 0, "by": 16}, ... ] },
    ...
  }
}
```

- `x, y, w, h` give the frame's rectangle in the sheet, in pixels.
- `bx, by` give the pixel offset of the asset's box top-left inside that frame.
- Frames are listed in the order `assets.json` describes.
- Every asset in `assets.json` appears, and nothing else.

## Checking

```
python3 tools/check_atlas.py sky_strike_u16.json sky_strike_u8.json
```

It checks:
- each atlas against `assets.json`: names, frame counts, box fit, overhang, fill, greyscale
- each sheet: size, gaps, stray pixels
- that the 8 px atlas is exactly half the 16 px one

Fix everything it reports, and run it again until it prints `0 problem(s)`.

## How to work

1. **Make a style sample first**, and stop for approval before going on. Draw `ship`, `jet`,
   `bomber`, `house`, `tree`, `tank`, `explosion_small` and `ground_m1` at unit 16, and deliver
   them as `style_sample.png` on the dark sky colour. Include a second copy downscaled to unit 8,
   to show that they still read at 1080p.
2. After approval, draw everything else in the same style.
3. Pack the sheets and write the atlases.
4. Run the checker until it is clean, then make `preview.png`.
5. Report the checker's output, and anything you were unsure of in `assets.json`.
