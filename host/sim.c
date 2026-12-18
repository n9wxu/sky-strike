// Host test harness: runs the game with a scripted/autopilot input and dumps
// selected frames as PPM so the renderer and rules can be checked off-device.
// usage: sim OUTDIR MISSION FRAMES EVERY [shield_at]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

extern const arcade_game_t game_sky;
#define sky_init game_sky.init
#define sky_step game_sky.step
#define sky_render game_sky.render

static uint16_t fb[SCR_W * SCR_H];

static void dump(const char *dir, int n) {
    char path[512];
    snprintf(path, sizeof path, "%s/f%05d.ppm", dir, n);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6 %d %d 255\n", SCR_W, SCR_H);
    for (int i = 0; i < SCR_W * SCR_H; i++) {
        uint16_t c = fb[i];
        unsigned char rgb[3] = {(unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    int mission = argc > 2 ? atoi(argv[2]) : 1;
    int frames = argc > 3 ? atoi(argv[3]) : 600;
    int every = argc > 4 ? atoi(argv[4]) : 60;
    int shield_at = argc > 5 ? atoi(argv[5]) : -1;
    sky_init(1234);
    input_t in = {0};
    // title: select mission
    for (int k = 1; k < mission; k++) {
        in.down = true; sky_step(&in); in.down = false; sky_step(&in);
    }
    in.a = true; sky_step(&in); in.a = false;
    for (int f = 0; f < frames; f++) {
        memset(&in, 0, sizeof in);
        // autopilot: alternate between high gun runs and low bomb runs
        int phase = (f / 150) % 2;
        int want_low = phase == 1;
        static int y_est = 30;  // rough tracking of commanded altitude
        if (want_low && y_est < 92) { in.down = true; y_est += 2; }
        if (!want_low && y_est > 30) { in.up = true; y_est -= 2; }
        in.a = (f % 3) != 0;
        in.right = (f / 60) % 3 == 0;
        in.left = (f / 60) % 3 == 2;
        in.b = (f == shield_at);
        sky_step(&in);
        if (f % every == 0) { sky_render(fb); dump(dir, f); }
    }
    return 0;
}
