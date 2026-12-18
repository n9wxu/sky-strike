// PICO ARCADE synth: MML music, layered sound effects, engine drone, stereo echo.
// Platform-free float DSP. The platform owns the audio thread and the locking:
// call synth_render() from the audio callback, everything else from the game.
#pragma once
#include "game.h"

void synth_init(float sample_rate);
void synth_render(float *lr, int frames);           // interleaved stereo, overwrites lr

void synth_sfx(int id);
void synth_engine(float speed, bool bay_open, bool on);
void synth_music(const tune_t *t);
void synth_jingle(const char *mml);
void synth_volume(float music, float effects);      // 0..1 each

// Length of one MML track in ticks (192 per whole note), or -1 on a syntax error
// (msg gets the reason). drums: parse as a drum track (k s h o x).
int mml_length(const char *mml, bool drums, char *msg, int msg_n);
// Checks a tune's four tracks: they must parse and be the same length.
// Returns true when good; msg explains otherwise.
bool tune_check(const tune_t *t, char *msg, int msg_n);
