// SKY STRIKE sound: a tiny synth on core 1, PWM out on one pin into an LM386.
//
// Output: GP26 PWM, 8-bit, ~488 kHz carrier (filtered out by the RC + amp).
// Sample clock: PWM slice 0 used purely as a 22.05 kHz timer (its pins are not
// muxed to PWM, so nothing appears on GP0/GP1). Core 1 polls its wrap flag.
// Core 0 sends events through the inter-core FIFO and never waits on audio.
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include "game.h"
#include "audio.h"

#define AUDIO_PIN   26
#define CLOCK_SLICE 0
#define SR          22050
#define NV          6
#define MASTER      200        // /256 overall level

enum { W_SQ, W_TRI, W_NOISE };

typedef struct { uint16_t hz, ms; } note_t;

typedef struct {
    bool on;
    uint8_t wave;
    uint32_t phase, inc;
    int32_t slide;            // inc change per ms
    int32_t vol, decay;       // vol in 1/256 units of full scale (0..127<<8), decay per ms
    int32_t ms;               // time left on this note / effect
    uint32_t vib_depth;       // inc swing, 0 = off
    uint16_t vib_ms, vib_t;
    const note_t *seq; uint8_t seq_n, seq_i; int32_t seq_vol;
    int8_t out;               // noise sample-and-hold
} voice_t;

static voice_t V[NV];
static uint32_t lfsr = 0xACE1u;

// engine drone
static uint32_t eng_phase, eng_inc, eng_target;
static int32_t eng_vol, eng_vol_target;
static uint32_t eng_nphase; static int8_t eng_nout;

static inline uint32_t hz_inc(uint32_t hz) { return (uint32_t)(((uint64_t)hz << 32) / SR); }
static inline int32_t hz_slide(float hz_per_ms) { return (int32_t)(hz_per_ms * 4294967296.0f / SR); }

static voice_t *alloc_voice(void) {
    voice_t *best = &V[0];
    for (int i = 0; i < NV; i++) {
        if (!V[i].on) return &V[i];
        if (V[i].vol < best->vol) best = &V[i];   // steal the quietest
    }
    return best;
}

static voice_t *tone(int wave, float hz, float slide_hz_ms, int vol, int ms, int decay_to) {
    voice_t *v = alloc_voice();
    *v = (voice_t){0};
    v->on = true; v->wave = (uint8_t)wave;
    v->inc = hz_inc((uint32_t)hz); v->slide = hz_slide(slide_hz_ms);
    v->vol = vol << 8; v->ms = ms;
    v->decay = ms > 0 ? ((vol - decay_to) << 8) / ms : 0;
    return v;
}

static void seq(const note_t *notes, int n, int vol, int wave) {
    voice_t *v = alloc_voice();
    *v = (voice_t){0};
    v->on = true; v->wave = (uint8_t)wave; v->seq = notes; v->seq_n = (uint8_t)n; v->seq_i = 0;
    v->seq_vol = vol << 8; v->ms = 0;   // loads first note on the next control tick
}

#define C5 523
#define E5 659
#define G5 784
#define C6 1047
#define E6 1319
#define G6 1568
static const note_t N_CRATE[]  = {{C5, 50}, {E5, 50}, {G5, 50}, {C6, 50}, {E6, 50}, {G6, 90}};
static const note_t N_MOTHER[] = {{440, 110}, {330, 110}, {440, 110}, {330, 110}, {440, 110}, {330, 110}};
static const note_t N_START[]  = {{G5, 90}, {0, 20}, {G5, 90}, {0, 20}, {G5, 90}, {C6, 300}};
static const note_t N_CLEAR[]  = {{0, 700}, {C5, 110}, {E5, 110}, {G5, 110}, {C6, 200}, {0, 40}, {G5, 110}, {C6, 400}};
static const note_t N_OVER[]   = {{G5, 220}, {E5, 220}, {C5, 220}, {262, 600}};

static void trigger(int id) {
    voice_t *v;
    switch (id) {
    case SFX_GUN:     tone(W_SQ, 1500, -14.0f, 40, 45, 0); break;
    case SFX_BOMB:    tone(W_TRI, 2100, -1.7f, 45, 750, 25); break;               // falling whistle
    case SFX_THUD:    tone(W_NOISE, 700, -0.8f, 70, 180, 0); break;
    case SFX_BOOM:    tone(W_NOISE, 3500, -3.0f, 100, 400, 0); break;
    case SFX_BIGBOOM: tone(W_NOISE, 3000, -1.6f, 127, 1100, 0); break;
    case SFX_FLAK:    tone(W_SQ, 260, -0.8f, 35, 90, 0); break;
    case SFX_JET:     tone(W_NOISE, 7000, -6.0f, 45, 650, 0); break;              // whoosh
    case SFX_DIE:     tone(W_NOISE, 2500, -1.2f, 127, 1300, 0);
                      tone(W_SQ, 700, -0.45f, 55, 1300, 0); break;
    case SFX_SHIELD:  v = tone(W_TRI, 330, 0, 50, 1000, 20);
                      v->vib_depth = hz_inc(90); v->vib_ms = 70; break;           // warble
    case SFX_CRATE:   seq(N_CRATE, 6, 50, W_SQ); break;
    case SFX_MOTHER:  seq(N_MOTHER, 6, 28, W_SQ); break;
    case SFX_START:   seq(N_START, 6, 45, W_SQ); break;
    case SFX_CLEAR:   trigger(SFX_BIGBOOM); seq(N_CLEAR, 8, 50, W_SQ); break;
    case SFX_OVER:    seq(N_OVER, 4, 50, W_TRI); break;
    case SFX_BOARD:   tone(W_SQ, 900, 12.0f, 35, 50, 10); break;                   // chirp up: someone safe aboard
    case SFX_ROTATE:  tone(W_SQ, 180, 0, 30, 25, 0); break;                        // click
    case SFX_MENU:    tone(W_SQ, 1200, 0, 30, 30, 0); break;
    }
}

// once per millisecond: envelopes, slides, sequences
static void control_tick(void) {
    for (int i = 0; i < NV; i++) {
        voice_t *v = &V[i];
        if (!v->on) continue;
        if (v->seq && v->ms <= 0) {
            if (v->seq_i >= v->seq_n) { v->on = false; continue; }
            const note_t *n = &v->seq[v->seq_i++];
            v->inc = n->hz ? hz_inc(n->hz) : 0;
            v->vol = n->hz ? v->seq_vol : 0;
            v->ms = n->ms;
            v->decay = v->seq_vol / (n->ms * 3);   // slight fade per note
            continue;
        }
        if (--v->ms <= 0 && !v->seq) { v->on = false; continue; }
        int64_t inc = (int64_t)v->inc + v->slide;
        v->inc = inc < 0 ? 0 : (uint32_t)inc;
        v->vol -= v->decay;
        if (v->vol < 0) v->vol = 0;
        if (v->vib_depth && ++v->vib_t >= v->vib_ms) {
            v->vib_t = 0;
            v->inc += (v->inc & 1) ? -(int32_t)v->vib_depth : (int32_t)v->vib_depth;
            v->inc ^= 1;  // bit 0 remembers which side of the warble we are on
        }
    }
    // engine glides toward its target pitch / level
    eng_inc += ((int32_t)eng_target - (int32_t)eng_inc) / 64;
    eng_vol += (eng_vol_target - eng_vol) / 32;
}

static inline int8_t noise_step(void) {
    lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u);
    return (lfsr & 1) ? 127 : -127;
}

static inline int voice_sample(voice_t *v) {
    if (!v->on || v->vol <= 0) return 0;
    uint32_t old = v->phase;
    v->phase += v->inc;
    int s;
    switch (v->wave) {
    case W_SQ:  s = (v->phase & 0x80000000u) ? 127 : -127; break;
    case W_TRI: { uint32_t p = v->phase >> 23; s = (p < 256 ? (int)p : 511 - (int)p) - 128; break; }  // 9-bit tri
    default:    if (v->phase < old) v->out = noise_step(); s = v->out; break;
    }
    return (s * (v->vol >> 8)) >> 7;
}

static void handle_msg(uint32_t m) {
    if (m & 0x80000000u) {
        // engine: bits 0 on, 1 bay, 8..23 speed*100
        bool on = m & 1, bay = m & 2;
        uint32_t sp = (m >> 8) & 0xFFFF;
        eng_target = hz_inc(45 + sp * 20 / 100 + (bay ? 0 : 12));
        eng_vol_target = on ? ((bay ? 22 : 16) << 8) : 0;
    } else {
        trigger((int)m);
    }
}

static void core1_main(void) {
    int ctl = 0;
    for (;;) {
        while (!(pwm_hw->intr & (1u << CLOCK_SLICE))) tight_loop_contents();
        pwm_clear_irq(CLOCK_SLICE);

        while (multicore_fifo_rvalid()) handle_msg(multicore_fifo_pop_blocking());
        if (++ctl >= SR / 1000) { ctl = 0; control_tick(); }

        int mix = 0;
        for (int i = 0; i < NV; i++) mix += voice_sample(&V[i]);
        // engine: low pulse plus a little rumble
        uint32_t old = eng_nphase;
        eng_phase += eng_inc;
        eng_nphase += eng_inc * 6;
        if (eng_nphase < old) eng_nout = noise_step();
        int ev = eng_vol >> 8;
        mix += (((eng_phase >> 30) == 0 ? 127 : -42) * ev) >> 7;
        mix += (eng_nout * ev) >> 9;

        mix = (mix * MASTER) >> 8;
        if (mix > 127) mix = 127;
        if (mix < -128) mix = -128;
        pwm_set_gpio_level(AUDIO_PIN, (uint16_t)(mix + 128));
    }
}

void audio_init(void) {
    gpio_set_function(AUDIO_PIN, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(AUDIO_PIN);
    pwm_config c = pwm_get_default_config();
    pwm_config_set_wrap(&c, 255);
    pwm_init(slice, &c, true);
    pwm_set_gpio_level(AUDIO_PIN, 128);

    pwm_config t = pwm_get_default_config();
    pwm_config_set_wrap(&t, (uint16_t)(clock_get_hz(clk_sys) / SR - 1));
    pwm_init(CLOCK_SLICE, &t, true);

    multicore_launch_core1(core1_main);
}

// ---- called from the game on core 0: never block
void sfx(int id) {
    if (multicore_fifo_wready()) multicore_fifo_push_blocking((uint32_t)id);
}

void sfx_engine(float speed, bool bay_open, bool on) {
    static uint32_t last;
    uint32_t sp = speed > 0 ? (uint32_t)(speed * 100) : 0;
    uint32_t m = 0x80000000u | (sp & 0xFFFF) << 8 | (bay_open ? 2 : 0) | (on ? 1 : 0);
    if (m != last && multicore_fifo_wready()) { multicore_fifo_push_blocking(m); last = m; }
}
