// SKY STRIKE for Mac, Windows and the web browser: SDL3 window, keyboard, game
// controller, touch buttons (browser), and the synth for music and sound.
//
// usage: skystrike [--check] [--window | --fullscreen] [--shot FILE.ppm [TICKS]]
//   --check    check every tune and exit (status 1 on a problem)
//   --window / --fullscreen   start that way (otherwise: however it was last left; first run full screen)
//   --shot     run the title for TICKS ticks (default 60) and save the picture, no window
//
// Keys: W A S D (or arrows) move; Space = A (fire); O or Shift = B (shield); Enter = start;
//       Esc (or F, F11, Alt+Enter) switches between window and full screen; M music; Cmd+Q quits.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#include "game.h"
#include "synth.h"
#include "gfx.h"

#define APP_NAME "Sky Strike"

// ---------------------------------------------------------------- sound (the calls the game makes)
static SDL_AudioStream *audio;
#define MUSIC_VOL 0.1f                  // background music level (effects are 1.0)
static bool music_on = true;
static bool fullscreen = true;

// ---------------------------------------------------------------- settings (full screen, music)
static char settings_file[PATH_MAX];
#ifdef __EMSCRIPTEN__
// in the browser the file lives in memory: keep a copy in the page's local storage
EM_JS(void, settings_keep, (const char *path), {
    try { localStorage.setItem('skystrike.settings', FS.readFile(UTF8ToString(path), {encoding: 'utf8'})); } catch (e) {}
});
EM_JS(void, settings_fetch, (const char *path), {
    try { var t = localStorage.getItem('skystrike.settings'); if (t) FS.writeFile(UTF8ToString(path), t); } catch (e) {}
});
#endif
static void settings_load(void) {
    char *dir = SDL_GetPrefPath("julicher", APP_NAME);
    snprintf(settings_file, sizeof settings_file, "%ssettings.txt", dir ? dir : "./");
    SDL_free(dir);
#ifdef __EMSCRIPTEN__
    settings_fetch(settings_file);
#endif
    FILE *f = fopen(settings_file, "r");
    if (!f) return;
    char line[64];
    while (fgets(line, sizeof line, f)) {
        int v;
        if (sscanf(line, "fullscreen=%d", &v) == 1) fullscreen = v;
        if (sscanf(line, "music=%d", &v) == 1) music_on = v;
    }
    fclose(f);
}
static void settings_save(void) {
    FILE *f = fopen(settings_file, "w");
    if (!f) return;
    fprintf(f, "fullscreen=%d\nmusic=%d\n", fullscreen, music_on);
    fclose(f);
#ifdef __EMSCRIPTEN__
    settings_keep(settings_file);
#endif
}

// SDL asks for more audio: render it in chunks
static void SDLCALL audio_cb(void *ud, SDL_AudioStream *s, int additional, int total) {
    (void)ud; (void)total;
    static float buf[2 * 1024];
    int frames = additional / (int)(2 * sizeof(float));
    while (frames > 0) {
        int n = frames > 1024 ? 1024 : frames;
        synth_render(buf, n);
        SDL_PutAudioStreamData(s, buf, n * (int)(2 * sizeof(float)));
        frames -= n;
    }
}

#define LOCKED(stmt) do { if (audio) SDL_LockAudioStream(audio); stmt; if (audio) SDL_UnlockAudioStream(audio); } while (0)

void sfx(int id) { LOCKED(synth_sfx(id)); }
void sfx_engine(float speed, bool bay_open, bool on) { LOCKED(synth_engine(speed, bay_open, on)); }
void jingle(const char *mml) { LOCKED(synth_jingle(mml)); }
void music(const tune_t *t) { LOCKED(synth_music(t)); }

static int check_all(void) {
    int bad = 0;
    char msg[200];
    for (const tune_t *const *t = arcade_games[0]->tunes; t && *t; t++) {
        bool ok = tune_check(*t, msg, sizeof msg);
        printf("%s %s\n", ok ? "ok " : "BAD", msg);
        bad += !ok;
    }
    printf("%d bad tune(s)\n", bad);
    return bad ? 1 : 0;
}

// --shot: the title screen (or wherever TICKS ticks lead with no input) as a PPM, at 480x270
static int shot(const char *path, int ticks) {
    static uint16_t fb[SCR_W * 2 * SCR_H * 2];
    gfx_set_scale(2);
    game_init(12345);
    input_t none = {0};
    for (int i = 0; i < ticks; i++) game_step(&none);
    game_render(fb);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return 1; }
    fprintf(f, "P6 %d %d 255\n", FB_W, FB_H);
    for (int i = 0; i < FB_W * FB_H; i++) {
        uint16_t c = fb[i];
        unsigned char rgb[3] = {(unsigned char)((c >> 11) << 3 | (c >> 13)), (unsigned char)(((c >> 5) & 63) << 2 | ((c >> 9) & 3)),
                                (unsigned char)((c & 31) << 3 | ((c >> 2) & 7))};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    return 0;
}

// ---------------------------------------------------------------- input
static SDL_Gamepad *pad;
static int touch_bits;                  // the browser page's on-screen buttons (web_touch)

#ifdef __EMSCRIPTEN__
// the page's touch buttons: bit 0 up, 1 down, 2 left, 3 right, 4 A, 5 B
EMSCRIPTEN_KEEPALIVE void web_touch(int bits) { touch_bits = bits; }
#endif

static void open_pad(void) {
    if (pad) return;
    int n = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&n);
    for (int i = 0; ids && i < n && !pad; i++) {
        pad = SDL_OpenGamepad(ids[i]);
        if (pad) fprintf(stderr, "controller: %s\n", SDL_GetGamepadName(pad));
    }
    SDL_free(ids);
}

static input_t read_input(void) {
    const bool *k = SDL_GetKeyboardState(NULL);
    input_t in = {
        .up    = k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W] || (touch_bits & 1),
        .down  = k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S] || (touch_bits & 2),
        .left  = k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A] || (touch_bits & 4),
        .right = k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D] || (touch_bits & 8),
        .a     = k[SDL_SCANCODE_Z] || k[SDL_SCANCODE_SPACE] || k[SDL_SCANCODE_J] || (touch_bits & 16),
        .b     = k[SDL_SCANCODE_O] || k[SDL_SCANCODE_X] || k[SDL_SCANCODE_K] || k[SDL_SCANCODE_LSHIFT] || (touch_bits & 32),
        .start = k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER],
    };
    if (pad) {
        const int dead = 12000;
        int ax = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
        int ay = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
        in.up    |= ay < -dead || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP);
        in.down  |= ay > dead  || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
        in.left  |= ax < -dead || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
        in.right |= ax > dead  || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        // A or X fires, B or Y is the shield; triggers too
        in.a |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH) || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST)
             || SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16000;
        in.b |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST) || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_NORTH)
             || SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000;
        bool st = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START);
        in.start |= st;
        in.a |= st;
    }
    return in;
}

// ---------------------------------------------------------------- the frame loop
static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static uint16_t fb[SCR_W * 2 * SCR_H * 2];              // 480x270: the detailed sprites
static Uint64 freq, tick, next;
static bool running = true;

static void frame(void) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_EVENT_QUIT: running = false; break;
#ifndef __EMSCRIPTEN__
        case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:          // however it happened (keys or the green button)
            fullscreen = true; SDL_HideCursor(); settings_save(); break;
        case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
            fullscreen = false; SDL_ShowCursor(); settings_save(); break;
#endif
        case SDL_EVENT_GAMEPAD_ADDED: open_pad(); break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if (pad && ev.gdevice.which == SDL_GetGamepadID(pad)) { SDL_CloseGamepad(pad); pad = NULL; open_pad(); }
            break;
        case SDL_EVENT_KEY_DOWN: {
            SDL_Keycode key = ev.key.key;
            bool cmd = ev.key.mod & SDL_KMOD_GUI;
            if (((key == SDLK_ESCAPE || key == SDLK_F) && !ev.key.repeat) || key == SDLK_F11 || (key == SDLK_RETURN && (ev.key.mod & SDL_KMOD_ALT))) {
#ifdef __EMSCRIPTEN__
                if (key != SDLK_ESCAPE)                  // (the browser leaves full screen on Esc by itself)
#endif
                SDL_SetWindowFullscreen(win, !(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN));
            } else if (key == SDLK_M && !ev.key.repeat) {
                music_on = !music_on;
                LOCKED(synth_volume(music_on ? MUSIC_VOL : 0, 1));
                settings_save();
            } else if (key == SDLK_Q && cmd) running = false;
            break;
        }
        }
    }
    // fixed-rate game ticks (game_tick_hz: the game says how many a second); draw on every display refresh
    tick = freq / (Uint64)game_tick_hz();
    Uint64 now = SDL_GetPerformanceCounter();
    if (now - next > freq / 4) next = now;              // after a stall, don't race to catch up
    bool stepped = false;
    while (now >= next) {
        input_t in = read_input();
        game_step(&in);
        next += tick;
        stepped = true;
    }
    if (stepped) {
        game_render(fb);
        SDL_UpdateTexture(tex, NULL, fb, FB_W * 2);
    }
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    SDL_RenderTexture(ren, tex, NULL, NULL);
    SDL_RenderPresent(ren);
#ifdef __EMSCRIPTEN__
    if (!running) emscripten_cancel_main_loop();
#endif
}

// ---------------------------------------------------------------- main
int main(int argc, char **argv) {
    int want_fs = -1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--check")) return check_all();
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) return shot(argv[i + 1], i + 2 < argc ? atoi(argv[i + 2]) : 60);
        if (!strcmp(argv[i], "--window")) want_fs = 0;
        else if (!strcmp(argv[i], "--fullscreen")) want_fs = 1;
    }

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        if (!SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }
    }
    SDL_SetAppMetadata(APP_NAME, "1.0", "net.julicher.skystrike");
    settings_load();
    if (want_fs >= 0) fullscreen = want_fs;
    gfx_set_scale(2);
#ifdef __EMSCRIPTEN__
    fullscreen = false;
    win = SDL_CreateWindow(APP_NAME, SCR_W * 4, SCR_H * 4, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_FILL_DOCUMENT);
#else
    win = SDL_CreateWindow(APP_NAME, SCR_W * 4, SCR_H * 4, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
#endif
    ren = win ? SDL_CreateRenderer(win, NULL) : NULL;
    if (!win || !ren) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_SetRenderVSync(ren, 1);
    tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, FB_W, FB_H);
    SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
#ifdef __EMSCRIPTEN__
    // a browser window is any size (a phone too): fill as much of it as fits
    SDL_SetRenderLogicalPresentation(ren, FB_W, FB_H, SDL_LOGICAL_PRESENTATION_LETTERBOX);
#else
    SDL_SetRenderLogicalPresentation(ren, FB_W, FB_H, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
    SDL_SetWindowMinimumSize(win, SCR_W * 2, SCR_H * 2);
    if (fullscreen) { SDL_SetWindowFullscreen(win, true); SDL_HideCursor(); }
#endif

    SDL_AudioSpec spec = {.format = SDL_AUDIO_F32, .channels = 2, .freq = 48000};
    synth_init((float)spec.freq);
    audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audio_cb, NULL);
    synth_volume(music_on ? MUSIC_VOL : 0, 1);
    if (audio) SDL_ResumeAudioStreamDevice(audio);
    else fprintf(stderr, "no audio: %s\n", SDL_GetError());

    open_pad();
    game_init((uint32_t)SDL_GetPerformanceCounter() ^ 0xA5A5F00Du);
    game_render(fb);
    SDL_UpdateTexture(tex, NULL, fb, FB_W * 2);

    freq = SDL_GetPerformanceFrequency();
    tick = freq / (Uint64)game_tick_hz();
    next = SDL_GetPerformanceCounter();
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(frame, 0, false);           // the browser calls frame() for every screen refresh
    return 0;
#else
    while (running) frame();
    if (audio) SDL_DestroyAudioStream(audio);
    if (pad) SDL_CloseGamepad(pad);
    SDL_Quit();
    return 0;
#endif
}
