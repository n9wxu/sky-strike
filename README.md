# Sky Strike

A side-scrolling bomber in five missions: bomb the radar, destroy the tank, bomb the missile, stop the
tank, bomb the HQ. Fly low and the bomb bay opens; fly high and the gun fires. Bombs keep the ship's
speed, so a climb as you let go tosses them forward. A short shield costs fuel; supply crates on
parachutes refill fuel and bombs. An original game in the spirit of the 8-bit side-scrollers.

It began on a Raspberry Pi Pico with a 240x135 screen and still runs there. The same game builds for
Apple Silicon Macs (macOS 26 and later), 64-bit Windows and web browsers (WebAssembly, with touch
buttons on phones and tablets). Released at <https://games.julicher.net>, where it can also be played
in the browser.

![Mission 1](res/screenshot.jpg)

## Building (on a Mac)

    brew install cmake ninja mingw-w64      # mingw-w64 only for the Windows build
    tools/deps.sh                           # SDL3 for the Mac and Windows, into deps/
    make                                    # build/Sky Strike.app and build/win/Sky Strike/
    make run                                # build the Mac app and play, in a window
    make dist                               # build/Sky-Strike-mac.zip and build/Sky-Strike-windows.zip

Browser build (needs Emscripten, `brew install emscripten`):

    tools/deps.sh web
    make web                                # build/web/: index.html, skystrike.js, skystrike.wasm

Raspberry Pi Pico + Waveshare Pico-LCD-1.14 (needs the [Pico SDK](https://github.com/raspberrypi/pico-sdk)):

    PICO_SDK_PATH=~/pico-sdk make pico      # build/pico/sky_strike.uf2
    picotool load -f -x build/pico/sky_strike.uf2

Sound on the Pico is PWM on GP26 through an RC filter into an LM386 (see `pico/audio.c`).

Other targets: `make check` (every tune parses and its tracks line up), `make sim` (`build/sim OUTDIR
MISSION FRAMES EVERY` runs a mission off-screen and saves 240x135 pictures as PPM), `make fingerprint` (see below),
`make art` (the sprite sheets). `build/skystrike --shot FILE.png [TICKS [HEIGHT]]` saves the full-resolution picture
after TICKS ticks, HEIGHT lines high. To have `make win` copy the
Windows build to another PC's shared folder, put `DEPLOY = /path/to/folder` in `local.mk`.

## Checking that a change changed nothing

A clean-up should leave the game exactly as it was. `tools/fingerprint.sh` plays 21 scripted games
(the attract mode, every mission with and without an invincible ship) twice, once drawing the Pico's
240x135 picture and once drawing at full resolution, and keeps a hash of every frame (at full resolution:
of every drawing call) and every sound call:

    git archive HEAD | (mkdir -p /tmp/before && tar -x -C /tmp/before)
    make -C /tmp/before build/fingerprint && tools/fingerprint.sh /tmp/fp-before /tmp/before/build/fingerprint
    make build/fingerprint && tools/fingerprint.sh /tmp/fp-after
    tools/fingerprint.sh --compare /tmp/fp-before /tmp/fp-after     # "0 differ", or the first tick that does

## Layout

| Where | What it is |
|---|---|
| `src/sky/` | the game itself, platform-free (`sky.h` says which file does what) |
| `src/sky/tuning.h` | the numbers that decide how it plays: speeds, fuel, timings, points |
| `src/sky/levels.c` | the five missions: scenery, aircraft, targets (the `LEVELS` table) |
| `src/sky/entities.c` | every kind of thing in the world: what it is (the `KINDS` table) and how it moves |
| `src/sky/collide.c`, `player.c` | what happens when things meet; the ship |
| `src/sky/sky.c` | the screens (title, play, game over, ...) and the game's tick: `game_init`, `game_step` |
| `src/sky/attract.c` | the attract mode: the autopilot, high scores |
| `src/sky/sound.c`, `music.c` | when each sound and tune plays; the music, in MML (see `src/synth.c`) |
| `src/sky/render.c`, `draw.c`, `sprites.c` | the pictures: screens and HUD; each kind's picture at the Pico's 240x135; its sprite pixels |
| `src/sky/draw_art.c` | each kind's picture at the display's own resolution: which asset of the sprite sheet, which frame |
| `src/gfx.c` | drawing at 240x135 game pixels into an RGB565 framebuffer (the Pico), or through `canvas.h` (`gfx_hires`, text in Orbitron with its own spacing); the Pico's 5x7 font; random numbers |
| `src/canvas.h`, `canvas_sdl.c` | the full-resolution picture: asset frames, rectangles and gradients in game units, drawn by SDL's GPU renderer |
| `src/art.h`, `art_atlas.c`, `art_sheets.c` | the sprite sheets' asset ids and frames (made by `make art`), and the sheets built into the program |
| `src/synth.c` | the synthesiser: MML tunes, sound effects, engine drone, echo |
| `src/game.h` | what the game and each platform provide each other |
| `docs/gameplay.md` | how the game plays, with its numbers: enough to port it |
| `docs/art/` | the sprite-sheet brief and `assets.json`, the list of every graphic; `preview.png` shows them all |
| `art/` | the art as code: `atlas_art.py` draws each asset as SVG; `font_art.py` renders the text and logo from `fonts/` (Orbitron, SIL Open Font License, `fonts/OFL.txt`); `build_sheets.py` makes `res/art/` (`make art`) |
| `res/art/` | the sprite sheets and atlases, at 16 and 8 px per game unit |
| `src/main.c` | Mac, Windows and browser: SDL3 window, keyboard, controller, touch buttons, sound |
| `pico/` | the Pico: LCD driver (`main_pico.c`), PWM sound (`audio.c`), CMake |
| `web/shell.html` | the browser page around the WebAssembly build |
| `host/sim.c` | the off-screen test harness |
| `host/fingerprint.c` | plays scripted games and hashes every frame and sound: `tools/fingerprint.sh` proves a change left the game alone |
| `tools/` | `deps.sh` fetches and builds SDL3; `mkicon.sh`, `mkico.py` make the icons; `release.sh` publishes a release; `check_atlas.py` checks a sprite sheet |

Keys: arrows or W A S D fly, Space fires, Shift or O raises the shield, Enter starts, Esc switches full
screen, M turns the music off. Game controllers work. See `HOW_TO_PLAY.txt`.

Designed by Joe Julicher, programmed with Claude.
