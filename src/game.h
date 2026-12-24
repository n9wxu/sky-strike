// What the game and each platform (main.c, pico/) provide each other.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define SCR_W 240
#define SCR_H 135
#define GAME_FPS 30                 // the rate the game is tuned in
#define TICK_HZ  24                 // the rate it is played at: 80%

typedef struct {
    bool up, down, left, right;
    bool a, b;
    bool start;
} input_t;

// MML tracks (synth.c): lead, harmony, bass, drums, all the same length
typedef struct tune_s {
    const char *name;
    int bpm;
    const char *track[4];
} tune_t;

// the game (src/sky)
void game_init(uint32_t seed);
void game_step(const input_t *in);
bool game_in_menus(void);               // the title and its attract pages, not a mission
void game_render(uint16_t *fb);         // into an RGB565 SCR_W x SCR_H framebuffer (the Pico)
void game_draw(void);                   // at the display's own resolution, through canvas.h
extern const tune_t *const SKY_TUNES[]; // NULL-terminated

// the platform; pico/nosound.c has silent weak versions
enum {
    SFX_GUN, SFX_BOMB, SFX_BOOM, SFX_BIGBOOM, SFX_DIE, SFX_CRATE, SFX_SHIELD,
    SFX_JET, SFX_MOTHER, SFX_FLAK, SFX_CLEAR, SFX_START, SFX_OVER, SFX_THUD,
    SFX_COUNT
};
void sfx(int id);
void sfx_engine(float speed, bool bay_open, bool on);  // every tick
void music(const tune_t *t);                           // NULL: fade out; the same tune again: no change
