// Silent stand-ins for the sound calls. Weak, so a platform's real versions win
// (the Pico's audio.c has sfx/sfx_engine; the macOS synth has all four).
#include "game.h"

__attribute__((weak)) void sfx(int id) { (void)id; }
__attribute__((weak)) void sfx_engine(float speed, bool bay_open, bool on) { (void)speed; (void)bay_open; (void)on; }
__attribute__((weak)) void music(const tune_t *t) { (void)t; }
__attribute__((weak)) void jingle(const char *mml) { (void)mml; }
