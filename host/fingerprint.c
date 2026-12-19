// Behaviour fingerprint: plays the game through scripted scenarios and prints one line per
// tick with a hash of the picture and of every sound call made during the tick. The picture
// is the 240x135 framebuffer (DRAW 1) or every canvas call game_draw() makes (DRAW hd).
// Two builds that print the same lines play the same game, picture for picture and sound for
// sound, so a refactor can prove it changed nothing (tools/fingerprint.sh compares builds).
//
// usage: fingerprint SCENARIO SEED DRAW TICKS
//   attract   no input at all: the title, then the attract-mode demo flights and pages, over and over
//   god       random stick and buttons through every mission, the ship never dies (GAME_TEST hook)
//   mortal    random stick and buttons; game over, back to the title, start again
//   sim       host/sim.c's scripted pilot on mission SEED % 5 + 1
// Built with -DGAME_TEST; uses only the game's public interface and its test hooks.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "canvas.h"

void game_test_god(void);
int game_test_level(void);
int game_test_state(void);

// ---------------------------------------------------------------- hashing
static uint64_t ev_hash;
static uint64_t fnv(uint64_t h, const void *p, size_t n) {
    const unsigned char *b = p;
    for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ull; }
    return h;
}
static void ev(const char *tag, const void *p, size_t n) {
    ev_hash = fnv(ev_hash, tag, strlen(tag));
    ev_hash = fnv(ev_hash, p, n);
}

// the sound calls the game makes: folded into the hash instead of played
void sfx(int id) { ev("sfx", &id, sizeof id); }
void sfx_engine(float speed, bool bay_open, bool on) {
    ev("eng", &speed, sizeof speed); ev("bay", &bay_open, sizeof bay_open); ev("on", &on, sizeof on);
}
void music(const tune_t *t) { const char *n = t ? t->name : "-"; ev("mus", n, strlen(n)); }

// the high-resolution picture: each call folded into the frame's hash
static uint64_t canvas_hash;
static void draw_call(const char *tag, const float *v, int n, int k0, int k1) {
    canvas_hash = fnv(canvas_hash, tag, strlen(tag));
    canvas_hash = fnv(canvas_hash, v, sizeof *v * (size_t)n);
    canvas_hash = fnv(canvas_hash, &k0, sizeof k0);
    canvas_hash = fnv(canvas_hash, &k1, sizeof k1);
}
void canvas_art(const art_draw_t *d) {
    float v[5] = {d->x, d->y, d->sx, d->sy, d->show};
    draw_call("art", v, 5, d->asset * 1000 + d->frame, d->tint | d->flip << 16 | d->flash << 17);
}
void canvas_rect(float x, float y, float w, float h, uint16_t c) { draw_call("rect", (float[]){x, y, w, h}, 4, c, 0); }
void canvas_gradient_v(float y0, float y1, uint16_t top, uint16_t bottom) { draw_call("grad", (float[]){y0, y1}, 2, top, bottom); }

// ---------------------------------------------------------------- inputs
static uint32_t r = 1;
static uint32_t xr(void) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }

static input_t random_input(int tick) {
    static input_t in;
    static int hold;
    if (--hold <= 0) {
        uint32_t k = xr();
        in.up = (k & 3) == 0; in.down = (k & 3) == 1;
        in.left = ((k >> 2) & 3) == 0; in.right = ((k >> 2) & 3) == 1;
        in.a = ((k >> 4) & 3) != 0;
        hold = 6 + (int)((k >> 8) % 24);
    }
    input_t out = in;
    out.a = in.a && (tick % 3) != 0;          // the trigger is pressed and released
    out.b = (xr() % 97) == 0;                 // now and then the shield
    out.start = false;
    return out;
}

static input_t sim_input(int f) {
    static int y_est = 30;
    input_t in = {0};
    int want_low = (f / 150) % 2 == 1;
    if (want_low && y_est < 92) { in.down = true; y_est += 2; }
    if (!want_low && y_est > 30) { in.up = true; y_est -= 2; }
    in.a = (f % 3) != 0;
    in.right = (f / 60) % 3 == 0;
    in.left = (f / 60) % 3 == 2;
    return in;
}

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: fingerprint attract|god|mortal|sim SEED 1|hd TICKS\n"); return 2; }
    const char *sc = argv[1];
    uint32_t seed = (uint32_t)strtoul(argv[2], NULL, 10);
    bool hires = !strcmp(argv[3], "hd");
    int ticks = atoi(argv[4]);
    bool attract = !strcmp(sc, "attract"), god = !strcmp(sc, "god"), mortal = !strcmp(sc, "mortal"), sim = !strcmp(sc, "sim");
    if (!attract && !god && !mortal && !sim) { fprintf(stderr, "unknown scenario %s\n", sc); return 2; }
    r = seed * 2654435761u + 1;
    static uint16_t fb[SCR_W * SCR_H];
    game_init(seed);
    int start_mission = (int)(seed % 5);       // god / sim: which mission to start on
    int picked = -1, sim_t = 0;
    for (int t = 0; t < ticks; t++) {
        ev_hash = 1469598103934665603ull;
        input_t in = {0};
        int st = game_test_state();
        if (!attract) {
            if (st == 0) {                     // the title: choose the mission, then fire
                if (picked < start_mission) { in.down = (t & 1) == 0; if (in.down) picked++; }
                else in.a = (t & 1) == 0;
                if (mortal) picked = start_mission;
            } else {
                picked = -1;
                in = sim ? sim_input(sim_t++) : random_input(t);
            }
        }
        game_step(&in);
        if (god) game_test_god();
        canvas_hash = 1469598103934665603ull;
        if (hires) game_draw();
        else game_render(fb);
        uint64_t fh = hires ? canvas_hash : fnv(1469598103934665603ull, fb, sizeof fb);
        printf("%d %d %d %016llx %016llx\n", t, game_test_state(), game_test_level(), (unsigned long long)fh, (unsigned long long)ev_hash);
    }
    return 0;
}
