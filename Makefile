# SKY STRIKE: a side-scrolling bomber for the Mac, Windows, the web browser and the Raspberry Pi Pico.
#   make          build/Sky Strike.app (self-contained: SDL3 inside), and the Windows build
#   make mac      just the Mac app            make run    build it and play (log on stderr)
#   make win      build/win/Sky Strike/ (SkyStrike.exe + SDL3.dll); also copied to DEPLOY (local.mk) when that is reachable
#   make web      build/web/: the game for a web browser (WebAssembly)
#   make dist     build/Sky-Strike-mac.zip and build/Sky-Strike-windows.zip, to share
#   make pico     build/pico/sky_strike.uf2 (needs the Pico SDK in PICO_SDK_PATH)
#   make check    check every tune          make sim    the off-screen test harness (host/sim.c)
#   make fingerprint   build/fingerprint: plays scripted games and hashes every frame and sound (tools/fingerprint.sh)
#   make art           res/art: the sprite sheets, rebuilt from art/atlas_art.py and checked (needs rsvg-convert)
# SDL3 comes from deps/: tools/deps.sh mac | win | web fetches and builds it.
CC      = cc
HERE    = $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
# SDL3 built for macOS 26 so the app runs on 26 and later (Homebrew's needs the newest macOS)
SDL     = $(or $(wildcard $(HERE)/deps/sdl3-macos26),$(shell brew --prefix sdl3 2>/dev/null || echo /opt/homebrew))
MACMIN  = -mmacosx-version-min=26.0
CFLAGS  = -O2 -Wall -Wextra -Wno-unused-parameter -std=gnu11 -fno-common -Isrc
GAME    = $(wildcard src/sky/*.c) src/gfx.c src/art_atlas.c
SRC     = src/main.c src/canvas_sdl.c src/art_sheets.c src/synth.c $(GAME)
HDRS    = $(wildcard src/*.h src/sky/*.h) res/art/sky_strike_u16.png res/art/sky_strike_u8.png
APP     = build/Sky Strike.app
WSDL    = $(firstword $(wildcard deps/SDL3/*/x86_64-w64-mingw32))
WOUT    = build/win/Sky Strike
# DEPLOY: a folder on a Windows PC (a mounted share) that make win keeps up to date; set it in local.mk (not in git)
DEPLOY  =
-include local.mk

all: mac win
mac: build/app.stamp

build/skystrike: $(SRC) $(HDRS) | build
	$(CC) $(CFLAGS) $(MACMIN) -I$(SDL)/include -o $@ $(SRC) -L$(SDL)/lib -Wl,-rpath,$(SDL)/lib -lSDL3 -lm

# (the bundle's name has a space, which make targets cannot: a stamp file stands in)
build/app.stamp: build/skystrike res/icon.png Info.plist HOW_TO_PLAY.txt
	rm -rf "$(APP)"
	mkdir -p "$(APP)/Contents/MacOS" "$(APP)/Contents/Frameworks" "$(APP)/Contents/Resources"
	cp build/skystrike "$(APP)/Contents/MacOS/skystrike"
	cp Info.plist "$(APP)/Contents/Info.plist"
	cp "$$(realpath $(SDL)/lib/libSDL3.0.dylib)" "$(APP)/Contents/Frameworks/libSDL3.0.dylib"
	chmod u+w "$(APP)/Contents/Frameworks/libSDL3.0.dylib"
	install_name_tool -id @rpath/libSDL3.0.dylib "$(APP)/Contents/Frameworks/libSDL3.0.dylib" 2>/dev/null
	install_name_tool -change $$(otool -L build/skystrike | awk '/libSDL3/ {print $$1}') @rpath/libSDL3.0.dylib \
	    -delete_rpath $(SDL)/lib -add_rpath @executable_path/../Frameworks "$(APP)/Contents/MacOS/skystrike" 2>/dev/null
	tools/mkicon.sh res/icon.png "$(APP)/Contents/Resources/skystrike.icns"
	codesign --force -s - "$(APP)/Contents/Frameworks/libSDL3.0.dylib"
	codesign --force -s - "$(APP)"
	touch $@
	@echo "built $(APP)"

run: mac
	"$(APP)/Contents/MacOS/skystrike" --window

check: build/skystrike
	build/skystrike --check

# ---- Windows, cross-compiled with mingw-w64 (brew install mingw-w64; SDL3's mingw package: tools/deps.sh win)
win: build/win.stamp
	@if [ -n "$(DEPLOY)" ] && [ -d "$$(dirname "$(DEPLOY)")" ]; then $(MAKE) --no-print-directory deploy || true; fi

build/win/icon.o: res/icon.png icon.rc
	mkdir -p build/win
	python3 tools/mkico.py res/icon.png build/win/skystrike.ico
	x86_64-w64-mingw32-windres -I build/win icon.rc -O coff -o $@

build/win.stamp: $(SRC) $(HDRS) build/win/icon.o HOW_TO_PLAY.txt
	@test -n "$(WSDL)" || { echo "SDL3's mingw package is missing: run tools/deps.sh win"; exit 1; }
	mkdir -p "$(WOUT)"
	x86_64-w64-mingw32-gcc $(CFLAGS) -I$(WSDL)/include -mwindows -o "$(WOUT)/SkyStrike.exe" $(SRC) build/win/icon.o \
	    -L$(WSDL)/lib -lSDL3 -lm -static-libgcc
	cp $(WSDL)/bin/SDL3.dll "$(WOUT)/"
	cp HOW_TO_PLAY.txt "$(WOUT)/How to play.txt"
	touch $@
	@echo "built $(WOUT)"

# copy only what changed; a running SkyStrike.exe can't be overwritten but can be renamed aside
deploy: build/win.stamp
	@test -n "$(DEPLOY)" && test -d "$$(dirname "$(DEPLOY)")" || { echo "set DEPLOY in local.mk to a reachable folder"; exit 1; }
	@mkdir -p "$(DEPLOY)"
	@for f in "$(WOUT)"/*; do \
	    n=$$(basename "$$f"); \
	    if cmp -s "$$f" "$(DEPLOY)/$$n"; then continue; fi; \
	    cp "$$f" "$(DEPLOY)/$$n.new" || exit 1; \
	    if mv -f "$(DEPLOY)/$$n.new" "$(DEPLOY)/$$n" 2>/dev/null; then echo "deployed $$n"; \
	    else \
	        rm -f "$(DEPLOY)/$$n.old" 2>/dev/null; \
	        if mv "$(DEPLOY)/$$n" "$(DEPLOY)/$$n.old" && mv "$(DEPLOY)/$$n.new" "$(DEPLOY)/$$n"; then \
	            echo "deployed $$n (the running copy was moved aside: restart Sky Strike there)"; \
	        else rm -f "$(DEPLOY)/$$n.new"; echo "could not replace $$n"; exit 1; fi; \
	    fi; \
	done
	@rm -f "$(DEPLOY)"/._* "$(DEPLOY)"/*.old 2>/dev/null; true
	@echo "$(DEPLOY) is up to date"

dist: mac win
	rm -rf build/dist build/Sky-Strike-mac.zip build/Sky-Strike-windows.zip
	mkdir -p "build/dist/Sky Strike"
	cp -R "$(APP)" "build/dist/Sky Strike/"
	cp HOW_TO_PLAY.txt "build/dist/Sky Strike/How to play.txt"
	cd build/dist && ditto -c -k --norsrc --keepParent "Sky Strike" ../Sky-Strike-mac.zip
	cd build/win && zip -qr ../Sky-Strike-windows.zip "Sky Strike"
	@ls -lh build/*.zip | awk '{print "built " $$NF " (" $$5 ")"}'

# ---- the browser build: SDL3 built for the web by tools/deps.sh web
WEBSDL  = deps/sdl3-web
web: build/web/index.html
build/web/index.html: $(SRC) $(HDRS) web/shell.html
	@test -f $(WEBSDL)/lib/libSDL3.a || { echo "build SDL3 for the web first: tools/deps.sh web"; exit 1; }
	mkdir -p build/web
	emcc $(CFLAGS) -I$(WEBSDL)/include -o build/web/skystrike.js $(SRC) $(WEBSDL)/lib/libSDL3.a \
	    -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web -sEXIT_RUNTIME=0 -sEXPORTED_FUNCTIONS=_main,_web_touch -sEXPORTED_RUNTIME_METHODS=ccall
	sed "s/@BUILD@/$$(cat build/web/skystrike.js build/web/skystrike.wasm | shasum | cut -c1-12)/" web/shell.html > build/web/index.html
	@ls -lh build/web | awk 'NR>1 {print "built build/web/" $$NF " (" $$5 ")"}'

# ---- the Pico
pico:
	cmake -S pico -B build/pico && cmake --build build/pico
	@ls -l build/pico/sky_strike.uf2

sim: build/sim
build/sim: host/sim.c $(GAME) src/canvas_none.c pico/nosound.c $(HDRS) | build
	$(CC) $(CFLAGS) -o $@ host/sim.c $(GAME) src/canvas_none.c pico/nosound.c -lm

# the behaviour fingerprint: same output before and after a change = the game plays the same
fingerprint: build/fingerprint
build/fingerprint: host/fingerprint.c $(GAME) $(HDRS) | build
	$(CC) $(CFLAGS) -DGAME_TEST -o $@ host/fingerprint.c $(GAME) -lm

build:
	mkdir -p build
clean:
	rm -rf build
# the sprite sheets (docs/art/sprite-sheet-brief.md); Pillow lives in a venv of its own
ART_PY = build/artvenv/bin/python
build/artvenv: | build
	python3 -m venv $@ && $@/bin/pip -q install pillow
art: build/artvenv
	$(ART_PY) art/build_sheets.py res/art docs/art/preview.png src
	python3 tools/check_atlas.py res/art/sky_strike_u16.json res/art/sky_strike_u8.json

.PHONY: all mac win web run check deploy dist pico sim fingerprint art clean
