// PICO ARCADE synth: MML music, layered sound effects, engine drone, stereo echo.
//
// ---- MML, as used by tune_t tracks and jingle()
//   c d e f g a b   note, then + or # (sharp) or - (flat), then a length, then dots
//   r               rest
//   {ceg}4          arpeggio: the notes cycle every 1/60 s for the given length
//   ^8              tie: add a length to the note before it
//   l8              default length (1 2 4 8 16 32, 3 6 12 24 for triplets, dots allowed)
//   o4 > <          octave (o4 c = middle C), up, down
//   v0..15          volume
//   q1..8           gate: how much of each note sounds (8 = legato)
//   @0..5           wave: 0 pulse 12.5%, 1 pulse 25%, 2 square, 3 triangle, 4 saw, 5 sine
//   y0..9           vibrato depth in tenths of a semitone (starts 0.15 s into a note)
//   t120            tempo (jingles only; a tune's tempo is its bpm)
//   [ ... ]3        repeat (default 2), nests 4 deep
//   ;               jingle only: starts the next part, played at the same time
//   |  and spaces   ignored, for readability
// Drum tracks use k (kick), s (snare), h (closed hat), o (open hat), x (crash), r.
#include "synth.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define TPW        192        // ticks per whole note
#define MAX_REP    4
#define MAX_ARP    8
#define N_SFXV     12
#define N_JINGLE   4
#define ECHO_MAX   32768

enum { W_P12, W_P25, W_SQ, W_TRI, W_SAW, W_SINE, W_NOISE };
enum { EV_END, EV_NOTE, EV_REST, EV_DRUM };
enum { DR_KICK, DR_SNARE, DR_HAT, DR_OHAT, DR_CRASH };

static float SR = 44100;

// ---------------------------------------------------------------- MML parser
typedef struct {
    const char *src;
    int pos, oct, len, vol, wave, gate, vib, bpm;
    int rep_pos[MAX_REP], rep_left[MAX_REP], depth;
    bool drums;
    const char *err;
} mml_t;

typedef struct {
    int kind, ticks, gate_ticks, n;
    uint8_t note[MAX_ARP];     // MIDI numbers, or the drum id
} ev_t;

static void mml_start(mml_t *m, const char *src, bool drums, int bpm) {
    memset(m, 0, sizeof *m);
    m->src = src; m->drums = drums; m->bpm = bpm;
    m->oct = 4; m->len = TPW / 8; m->vol = 10; m->wave = W_SQ; m->gate = 7;
}

static int peek(mml_t *m) {
    for (;;) {
        char c = m->src[m->pos];
        if (c == ' ' || c == '\t' || c == '\n' || c == '|') { m->pos++; continue; }
        return c;
    }
}
static bool is_digit(int c) { return c >= '0' && c <= '9'; }
static int number(mml_t *m, int def) {
    peek(m);
    if (!is_digit(m->src[m->pos])) return def;
    int n = 0;
    while (is_digit(m->src[m->pos])) n = n * 10 + (m->src[m->pos++] - '0');
    return n;
}
// a length: optional number (1/n of a whole note), then dots; def when no number
static int length(mml_t *m, int def) {
    int n = number(m, 0);
    int t = n ? TPW / n : def;
    if (n && TPW % n) m->err = "length does not divide 192";
    int add = t;
    while (m->src[m->pos] == '.') { m->pos++; add /= 2; t += add; }
    return t;
}
static int semitone(int c) {
    static const int S[7] = {9, 11, 0, 2, 4, 5, 7};   // a b c d e f g
    return S[c - 'a'];
}
static int accidental(mml_t *m) {
    int c = m->src[m->pos];
    if (c == '+' || c == '#') { m->pos++; return 1; }
    if (c == '-') { m->pos++; return -1; }
    return 0;
}

// Reads commands up to the next note / rest / drum hit. Loops back to the start
// at the end when loop is set (and the track has made any sound at all).
static void mml_next(mml_t *m, ev_t *ev, bool loop) {
    int guard = 0;
    memset(ev, 0, sizeof *ev);
    for (;;) {
        int c = peek(m);
        if (c == 0 || c == ';') {
            if (!loop || ++guard > 1) { ev->kind = EV_END; return; }
            int bpm = m->bpm;
            mml_start(m, m->src, m->drums, bpm);
            continue;
        }
        m->pos++;
        if (m->drums && (c == 'k' || c == 's' || c == 'h' || c == 'o' || c == 'x')) {
            ev->kind = EV_DRUM;
            ev->note[0] = c == 'k' ? DR_KICK : c == 's' ? DR_SNARE : c == 'h' ? DR_HAT : c == 'o' ? DR_OHAT : DR_CRASH;
            ev->n = 1;
            ev->ticks = length(m, m->len);
            ev->gate_ticks = ev->ticks;
            return;
        }
        if (c >= 'a' && c <= 'g') {
            int n = (m->oct + 1) * 12 + semitone(c) + accidental(m);
            ev->kind = EV_NOTE; ev->n = 1; ev->note[0] = (uint8_t)(n < 0 ? 0 : n > 127 ? 127 : n);
            ev->ticks = length(m, m->len);
            while (peek(m) == '^') { m->pos++; ev->ticks += length(m, m->len); }
            ev->gate_ticks = ev->ticks * m->gate / 8;
            return;
        }
        switch (c) {
        case 'r':
            ev->kind = EV_REST;
            ev->ticks = length(m, m->len);
            while (peek(m) == '^') { m->pos++; ev->ticks += length(m, m->len); }
            return;
        case '{': {
            int oct = m->oct;
            ev->kind = EV_NOTE;
            while ((c = peek(m)) && c != '}') {
                m->pos++;
                if (c == '>') oct++;
                else if (c == '<') oct--;
                else if (c >= 'a' && c <= 'g' && ev->n < MAX_ARP) {
                    int n = (oct + 1) * 12 + semitone(c) + accidental(m);
                    ev->note[ev->n++] = (uint8_t)(n < 0 ? 0 : n > 127 ? 127 : n);
                } else { m->err = "bad character in an arpeggio"; ev->kind = EV_END; return; }
            }
            if (c != '}') { m->err = "unclosed {"; ev->kind = EV_END; return; }
            m->pos++;
            if (!ev->n) { m->err = "empty arpeggio"; ev->kind = EV_END; return; }
            ev->ticks = length(m, m->len);
            while (peek(m) == '^') { m->pos++; ev->ticks += length(m, m->len); }
            ev->gate_ticks = ev->ticks * m->gate / 8;
            return;
        }
        case 'l': m->len = length(m, m->len); break;
        case 'o': m->oct = number(m, 4); break;
        case '>': m->oct++; break;
        case '<': m->oct--; break;
        case 'v': m->vol = number(m, 10); if (m->vol > 15) m->vol = 15; break;
        case 'q': m->gate = number(m, 7); if (m->gate < 1) m->gate = 1; if (m->gate > 8) m->gate = 8; break;
        case '@': m->wave = number(m, 2); if (m->wave > W_SINE) m->wave = W_SQ; break;
        case 'y': m->vib = number(m, 0); break;
        case 't': m->bpm = number(m, 120); if (m->bpm < 20) m->bpm = 20; break;
        case '[':
            if (m->depth >= MAX_REP) { m->err = "repeats nested too deep"; ev->kind = EV_END; return; }
            m->rep_pos[m->depth] = m->pos; m->rep_left[m->depth] = -1; m->depth++;
            break;
        case ']': {
            if (!m->depth) { m->err = "] without ["; ev->kind = EV_END; return; }
            int n = number(m, 2);
            int *left = &m->rep_left[m->depth - 1];
            if (*left < 0) *left = n - 1;
            if (*left > 0) { (*left)--; m->pos = m->rep_pos[m->depth - 1]; }
            else m->depth--;
            break;
        }
        default:
            m->err = "unknown command";
            ev->kind = EV_END;
            return;
        }
        if (m->err) { ev->kind = EV_END; return; }
    }
}

int mml_length(const char *mml, bool drums, char *msg, int msg_n) {
    mml_t m; ev_t ev;
    mml_start(&m, mml, drums, 120);
    int total = 0;
    for (int guard = 0; guard < 100000; guard++) {
        mml_next(&m, &ev, false);
        if (m.err) {
            if (msg) snprintf(msg, (size_t)msg_n, "%s at column %d", m.err, m.pos);
            return -1;
        }
        if (ev.kind == EV_END) return total;
        total += ev.ticks;
    }
    if (msg) snprintf(msg, (size_t)msg_n, "runaway repeat");
    return -1;
}

bool tune_check(const tune_t *t, char *msg, int msg_n) {
    int len[4];
    for (int i = 0; i < 4; i++) {
        char e[96];
        len[i] = t->track[i] ? mml_length(t->track[i], i == 3, e, sizeof e) : 0;
        if (len[i] < 0) { snprintf(msg, (size_t)msg_n, "%s track %d: %s", t->name, i, e); return false; }
    }
    int ref = 0;
    for (int i = 0; i < 4; i++) if (len[i]) { ref = len[i]; break; }
    for (int i = 0; i < 4; i++) {
        if (len[i] && len[i] != ref) {
            snprintf(msg, (size_t)msg_n, "%s: track lengths differ (%d %d %d %d ticks, %d per bar)",
                     t->name, len[0], len[1], len[2], len[3], TPW);
            return false;
        }
    }
    snprintf(msg, (size_t)msg_n, "%s: %d bars", t->name, ref / TPW);
    return true;
}

// ---------------------------------------------------------------- oscillators
static uint32_t noise_s = 0x12345678u;
static inline float white(void) {
    noise_s ^= noise_s << 13; noise_s ^= noise_s >> 17; noise_s ^= noise_s << 5;
    return (float)(int32_t)noise_s * (1.0f / 2147483648.0f);
}
static inline float blep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
static inline float midi_hz(float n) { return 440.0f * powf(2.0f, (n - 69.0f) / 12.0f); }

// one band-limited oscillator sample; ph in [0,1)
static inline float osc(int wave, float ph, float dt) {
    switch (wave) {
    case W_P12: case W_P25: case W_SQ: {
        float duty = wave == W_P12 ? 0.125f : wave == W_P25 ? 0.25f : 0.5f;
        float v = ph < duty ? 1.0f : -1.0f;
        v += blep(ph, dt);
        float p2 = ph - duty; if (p2 < 0) p2 += 1.0f;
        v -= blep(p2, dt);
        return v * (wave == W_SQ ? 0.8f : 0.9f);
    }
    case W_TRI: return 4.0f * fabsf(ph - 0.5f) - 1.0f;
    case W_SAW: return (2.0f * ph - 1.0f - blep(ph, dt)) * 0.8f;
    case W_SINE: return sinf(ph * 6.2831853f);
    default: return 0;
    }
}

// ---------------------------------------------------------------- music + jingle channels
typedef struct {
    bool on, loop, drums;
    mml_t m;
    double wait;               // samples until the next event
    double gate;               // samples until the note releases
    float tick;                // samples per tick
    // the sounding note
    float hz[MAX_ARP]; int nhz, arp_i; float arp_t;
    float ph, env, amp, t_note; bool held; int wave, vib;
    float sustain, decay_s, pan, level;
} chan_t;

typedef struct { bool on; float t, amp, ph; } drum_t;

static struct {
    const tune_t *tune, *want;
    float gain, gain_target;
    chan_t ch[4];
    drum_t dr[5];
    float hat_lp, sn_lp1, sn_lp2, crash_lp;
} MU;

static chan_t JG[N_JINGLE];

static void chan_start(chan_t *c, const char *src, bool drums, bool loop, int bpm) {
    memset(c, 0, sizeof *c);
    c->on = src && *src; c->loop = loop; c->drums = drums;
    mml_start(&c->m, src ? src : "", drums, bpm);
    c->tick = SR * 60.0f / ((float)bpm * (TPW / 4));
    c->sustain = 0.7f; c->decay_s = 0.15f; c->level = 1.0f;
}

static void drum_hit(int id, float amp) {
    drum_t *d = &MU.dr[id];
    d->on = true; d->t = 0; d->amp = amp; d->ph = 0;
    if (id == DR_HAT) MU.dr[DR_OHAT].on = false;    // a closed hat chokes the open one
}

// advance a channel's sequencer by one sample
static void chan_seq(chan_t *c) {
    while (c->on && c->wait <= 0) {
        ev_t ev;
        mml_next(&c->m, &ev, c->loop);
        c->tick = SR * 60.0f / ((float)c->m.bpm * (TPW / 4));
        if (ev.kind == EV_END) { c->on = false; c->held = false; return; }
        c->wait += ev.ticks * c->tick;
        if (ev.kind == EV_REST) { c->held = false; continue; }
        if (ev.kind == EV_DRUM) { drum_hit(ev.note[0], (float)c->m.vol / 15.0f); continue; }
        c->nhz = ev.n; c->arp_i = 0; c->arp_t = 0;
        for (int i = 0; i < ev.n; i++) c->hz[i] = midi_hz(ev.note[i]);
        c->gate = ev.gate_ticks * c->tick;
        c->held = true; c->t_note = 0;
        c->wave = c->m.wave; c->vib = c->m.vib;
        c->amp = (float)c->m.vol / 15.0f;
        if (c->env < 0.02f) c->ph = 0;
    }
    c->wait -= 1;
    if (c->held && (c->gate -= 1) <= 0) c->held = false;
}

// one sample of a tonal channel (attack 4 ms, decay to sustain, release 40 ms)
static float chan_tone(chan_t *c) {
    float dt1 = 1.0f / SR;
    if (c->held) {
        if (c->t_note < 0.004f) c->env += (1.0f - c->env) * (dt1 / 0.004f) * 3.0f;
        else c->env += (c->sustain - c->env) * dt1 / c->decay_s;
    } else {
        c->env -= c->env * dt1 / 0.04f * 2.5f;
        if (c->env < 0.0005f) { c->env = 0; return 0; }
    }
    c->t_note += dt1;
    if (c->nhz > 1 && (c->arp_t += dt1) >= 1.0f / 60) { c->arp_t -= 1.0f / 60; c->arp_i = (c->arp_i + 1) % c->nhz; }
    float hz = c->hz[c->nhz > 1 ? c->arp_i : 0];
    if (c->vib && c->t_note > 0.15f)
        hz *= powf(2.0f, c->vib * 0.1f / 12.0f * sinf((c->t_note - 0.15f) * 6.2831853f * 5.5f));
    float dt = hz / SR;
    c->ph += dt; if (c->ph >= 1.0f) c->ph -= 1.0f;
    return osc(c->wave, c->ph, dt) * c->env * c->amp * c->level;
}

static float drums_sample(void) {
    float out = 0, dt1 = 1.0f / SR;
    drum_t *d;
    d = &MU.dr[DR_KICK];
    if (d->on) {
        float hz = 45.0f + 110.0f * expf(-d->t * 30.0f);
        d->ph += hz / SR; if (d->ph >= 1) d->ph -= 1;
        float e = expf(-d->t * 9.0f);
        out += sinf(d->ph * 6.2831853f) * e * d->amp * 1.1f;
        if (d->t < 0.003f) out += white() * 0.3f * d->amp;
        if ((d->t += dt1) > 0.5f) d->on = false;
    }
    d = &MU.dr[DR_SNARE];
    if (d->on) {
        float n = white();
        MU.sn_lp1 += (n - MU.sn_lp1) * 0.45f;
        MU.sn_lp2 += (MU.sn_lp1 - MU.sn_lp2) * 0.08f;
        float band = MU.sn_lp1 - MU.sn_lp2;
        d->ph += 185.0f / SR; if (d->ph >= 1) d->ph -= 1;
        out += (band * 1.3f * expf(-d->t * 16.0f) + sinf(d->ph * 6.2831853f) * 0.5f * expf(-d->t * 28.0f)) * d->amp;
        if ((d->t += dt1) > 0.4f) d->on = false;
    }
    for (int k = DR_HAT; k <= DR_OHAT; k++) {
        d = &MU.dr[k];
        if (!d->on) continue;
        float n = white();
        MU.hat_lp += (n - MU.hat_lp) * 0.5f;
        float hp = n - MU.hat_lp;
        out += hp * 0.55f * expf(-d->t * (k == DR_HAT ? 55.0f : 9.0f)) * d->amp;
        if ((d->t += dt1) > (k == DR_HAT ? 0.12f : 0.6f)) d->on = false;
    }
    d = &MU.dr[DR_CRASH];
    if (d->on) {
        float n = white();
        MU.crash_lp += (n - MU.crash_lp) * 0.3f;
        out += (n - MU.crash_lp) * 0.5f * expf(-d->t * 3.0f) * d->amp;
        if ((d->t += dt1) > 1.6f) d->on = false;
    }
    return out;
}

static void tune_load(const tune_t *t) {
    MU.tune = t;
    memset(MU.dr, 0, sizeof MU.dr);
    for (int i = 0; i < 4; i++) {
        chan_t *c = &MU.ch[i];
        chan_start(c, t ? t->track[i] : NULL, i == 3, true, t ? t->bpm : 120);
        // per-track character
        static const float SUS[4] = {0.75f, 0.5f, 0.9f, 1}, DEC[4] = {0.18f, 0.12f, 0.3f, 1};
        static const float PAN[4] = {-0.22f, 0.3f, 0.0f, 0.1f}, LVL[4] = {0.55f, 0.36f, 0.75f, 0.6f};
        c->sustain = SUS[i]; c->decay_s = DEC[i]; c->pan = PAN[i]; c->level = LVL[i];
    }
}

// ---------------------------------------------------------------- sound effects
typedef struct {
    uint8_t wave;
    float hz, hz_end, ms, vol, vol_end, lp, vib_hz, vib_semi, delay_ms;
} layer_t;

typedef struct {
    bool on; layer_t L;
    float t, ph, sh, sh_ph, lp, pan;
} sfxv_t;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"   // unset layer fields are 0
static const layer_t SFX[SFX_COUNT][3] = {
    [SFX_GUN]     = {{W_P25, 1700, 420, 55, .30f, 0}, {W_NOISE, 9000, 3000, 25, .14f, 0, 9000}},
    [SFX_BOMB]    = {{W_TRI, 2100, 650, 800, .26f, .10f, 0, 6, .12f}, {W_SINE, 4200, 1300, 800, .05f, .02f}},
    [SFX_BOOM]    = {{W_NOISE, 3500, 300, 480, .62f, 0, 2600}, {W_SINE, 95, 34, 320, .60f, 0}},
    [SFX_BIGBOOM] = {{W_NOISE, 3200, 140, 1300, .80f, 0, 1900}, {W_SINE, 72, 26, 950, .85f, 0}, {W_NOISE, 9000, 1500, 350, .30f, 0, 7000}},
    [SFX_DIE]     = {{W_NOISE, 2600, 180, 1400, .70f, 0, 2100}, {W_SQ, 720, 80, 1300, .26f, 0, 2500}, {W_SINE, 90, 30, 700, .6f, 0}},
    [SFX_SHIELD]  = {{W_TRI, 330, 470, 1000, .34f, .10f, 0, 13, 1.6f}, {W_SINE, 660, 940, 1000, .12f, .04f, 0, 13, 1.6f}},
    [SFX_JET]     = {{W_NOISE, 8000, 900, 750, .32f, 0, 4200}, {W_SAW, 220, 140, 750, .07f, 0, 900}},
    [SFX_FLAK]    = {{W_SQ, 260, 110, 95, .24f, 0, 1800}, {W_NOISE, 2400, 700, 90, .22f, 0, 3000}},
    [SFX_THUD]    = {{W_NOISE, 800, 200, 190, .45f, 0, 900}, {W_SINE, 130, 50, 160, .5f, 0}},
    [SFX_BOARD]   = {{W_P25, 900, 1600, 60, .24f, .08f}, {W_P25, 1350, 2400, 60, .10f, .03f, 0, 0, 0, 30}},
    [SFX_ROTATE]  = {{W_SQ, 190, 170, 28, .22f, 0, 2500}},
    [SFX_MENU]    = {{W_P25, 1000, 1500, 40, .22f, .05f}},
};
#pragma GCC diagnostic pop
// effects that are little tunes
static const char *const SFX_JINGLE[SFX_COUNT] = {
    [SFX_CRATE]  = "t150 @1 v10 o5 l32 q8 c e g >c e g16 ; t150 @0 v5 o4 l32 q8 r64 c e g >c e g16",
    [SFX_MOTHER] = "t136 @2 v5 o4 l16 q7 a e a e a e",
    [SFX_START]  = "t150 @1 v11 o5 l16 q5 g g g q8 >c4 ; t150 @0 v7 o4 l16 q5 b b b q8 >e4 ; t150 @3 v11 o3 l16 q5 g g g q8 c4",
    [SFX_CLEAR]  = "t140 @1 v11 o5 l16 r4^8. c8 e8 g8 >c4 r32 <g8 >c4.. ; t140 @0 v7 o4 l16 r4^8. g8 >c8 e8 g4 r32 d8 e4.. ; t140 @3 v12 o3 l16 r4^8. c8 c8 c8 c4 r32 g8 c4..",
    [SFX_OVER]   = "t96 @3 v12 o5 l8 g e c <c4. ; t96 @1 v6 o4 l8 e c <g e4.",
};

static sfxv_t SV[N_SFXV];
static int sfx_rr;

static void layer_play(const layer_t *L, float pan) {
    sfxv_t *v = NULL;
    for (int i = 0; i < N_SFXV; i++) if (!SV[i].on) { v = &SV[i]; break; }
    if (!v) v = &SV[sfx_rr++ % N_SFXV];
    memset(v, 0, sizeof *v);
    v->on = true; v->L = *L; v->pan = pan;
    v->t = -L->delay_ms / 1000.0f;
}

static float sfx_sample(sfxv_t *v) {
    const layer_t *L = &v->L;
    float dt1 = 1.0f / SR;
    v->t += dt1;
    if (v->t < 0) return 0;
    float dur = L->ms / 1000.0f, x = v->t / dur;
    if (x >= 1.0f) { v->on = false; return 0; }
    float hz = L->hz * powf(L->hz_end / L->hz, x);
    if (L->vib_semi > 0) hz *= powf(2.0f, L->vib_semi / 12.0f * sinf(v->t * 6.2831853f * L->vib_hz));
    float vol = L->vol + (L->vol_end - L->vol) * x;
    if (v->t < 0.002f) vol *= v->t / 0.002f;
    if (L->vol_end > 0 && dur - v->t < 0.012f) vol *= (dur - v->t) / 0.012f;
    float s;
    if (L->wave == W_NOISE) {
        // sample-and-hold noise at hz: lower = rumblier
        v->sh_ph += hz / SR;
        if (v->sh_ph >= 1.0f) { v->sh_ph -= floorf(v->sh_ph); v->sh = white(); }
        s = v->sh;
    } else {
        float dt = hz / SR;
        v->ph += dt; if (v->ph >= 1.0f) v->ph -= 1.0f;
        s = osc(L->wave, v->ph, dt);
    }
    if (L->lp > 0) {
        float a = 1.0f - expf(-6.2831853f * L->lp / SR);
        v->lp += (s - v->lp) * a;
        s = v->lp;
    }
    return s * vol;
}

// ---------------------------------------------------------------- engine drone
static struct { float hz, hz_t, vol, vol_t, ph, sh, sh_ph, lp; } EN;

// ---------------------------------------------------------------- echo
static float echo_l[ECHO_MAX], echo_r[ECHO_MAX];
static int echo_i, echo_dl, echo_dr;
static float echo_lp_l, echo_lp_r;

static float vol_music = 0.1f, vol_fx = 1.0f;     // music sits well under the effects

// ---------------------------------------------------------------- API
void synth_init(float sample_rate) {
    SR = sample_rate;
    memset(&MU, 0, sizeof MU);
    memset(SV, 0, sizeof SV);
    memset(JG, 0, sizeof JG);
    memset(&EN, 0, sizeof EN);
    memset(echo_l, 0, sizeof echo_l); memset(echo_r, 0, sizeof echo_r);
    echo_dl = (int)(SR * 0.23f); echo_dr = (int)(SR * 0.31f);
    if (echo_dl >= ECHO_MAX) echo_dl = ECHO_MAX - 1;
    if (echo_dr >= ECHO_MAX) echo_dr = ECHO_MAX - 1;
    EN.hz = EN.hz_t = 45;
}

void synth_volume(float music, float effects) { vol_music = music; vol_fx = effects; }

void synth_music(const tune_t *t) {
    if (t == MU.want) return;
    MU.want = t;
    if (!MU.tune) { tune_load(t); MU.gain = t ? 1 : 0; MU.gain_target = 1; }
    else MU.gain_target = 0;          // fade the old one out first
}

void synth_jingle(const char *mml) {
    // each ';' part takes a free jingle channel (or the oldest)
    const char *p = mml;
    while (p && *p) {
        chan_t *c = NULL;
        for (int i = 0; i < N_JINGLE; i++) if (!JG[i].on && JG[i].env == 0) { c = &JG[i]; break; }
        if (!c) { for (int i = 0; i < N_JINGLE; i++) if (!JG[i].on) { c = &JG[i]; break; } }
        if (!c) c = &JG[0];
        chan_start(c, p, false, false, 120);
        c->sustain = 0.8f; c->decay_s = 0.2f; c->level = 0.6f; c->pan = 0;
        p = strchr(p, ';');
        if (p) p++;
    }
}

void synth_sfx(int id) {
    if (id < 0 || id >= SFX_COUNT) return;
    if (SFX_JINGLE[id]) synth_jingle(SFX_JINGLE[id]);
    for (int i = 0; i < 3; i++)
        if (SFX[id][i].ms > 0) layer_play(&SFX[id][i], (i & 1) ? 0.12f : -0.05f);
    if (id == SFX_CLEAR) synth_sfx(SFX_BIGBOOM);
}

void synth_engine(float speed, bool bay_open, bool on) {
    EN.hz_t = 45.0f + speed * 20.0f + (bay_open ? 0 : 12);
    EN.vol_t = on ? (bay_open ? 0.13f : 0.10f) : 0;
}

void synth_render(float *lr, int frames) {
    float fade_step = 1.0f / (SR * 0.35f);
    for (int f = 0; f < frames; f++) {
        float L = 0, R = 0, wetL = 0, wetR = 0;

        // ---- music, with cross-fade when the tune changes
        if (MU.gain_target == 0 && MU.gain > 0) {
            MU.gain -= fade_step;
            if (MU.gain <= 0) { MU.gain = 0; tune_load(MU.want); if (MU.want) { MU.gain = 1; MU.gain_target = 1; } }
        }
        if (MU.tune) {
            float m = 0, mp = 0;
            for (int i = 0; i < 4; i++) {
                chan_t *c = &MU.ch[i];
                chan_seq(c);
                if (i == 3) continue;
                float s = chan_tone(c);
                m += s; mp += s * c->pan;
                if (i < 2) { wetL += s * 0.5f; wetR += s * 0.5f; }
            }
            float d = drums_sample() * MU.ch[3].level;
            float g = MU.gain * vol_music * 0.55f;
            L += (m - mp + d) * g; R += (m + mp + d) * g;
            wetL *= g; wetR *= g;
        }

        // ---- jingles
        for (int i = 0; i < N_JINGLE; i++) {
            chan_t *c = &JG[i];
            if (!c->on && c->env == 0) continue;
            chan_seq(c);
            float s = chan_tone(c) * vol_fx * 0.6f;
            L += s; R += s; wetL += s * 0.4f; wetR += s * 0.4f;
        }

        // ---- sound effects
        for (int i = 0; i < N_SFXV; i++) {
            if (!SV[i].on) continue;
            float s = sfx_sample(&SV[i]) * vol_fx * 0.9f;
            L += s * (1 - SV[i].pan); R += s * (1 + SV[i].pan);
            wetL += s * 0.25f; wetR += s * 0.25f;
        }

        // ---- engine drone: low pulse with a little rumble, low-passed
        EN.hz += (EN.hz_t - EN.hz) * 0.0004f;
        EN.vol += (EN.vol_t - EN.vol) * 0.0007f;
        if (EN.vol > 0.0005f) {
            float dt = EN.hz / SR;
            EN.ph += dt; if (EN.ph >= 1) EN.ph -= 1;
            EN.sh_ph += EN.hz * 6 / SR; if (EN.sh_ph >= 1) { EN.sh_ph -= 1; EN.sh = white(); }
            float s = osc(W_P25, EN.ph, dt) + EN.sh * 0.35f;
            EN.lp += (s - EN.lp) * 0.06f;
            s = EN.lp * EN.vol * vol_fx;
            L += s; R += s;
        }

        // ---- ping-pong echo
        int il = (echo_i - echo_dl + ECHO_MAX) % ECHO_MAX, ir = (echo_i - echo_dr + ECHO_MAX) % ECHO_MAX;
        float el = echo_l[il], er = echo_r[ir];
        echo_lp_l += (el - echo_lp_l) * 0.35f;
        echo_lp_r += (er - echo_lp_r) * 0.35f;
        echo_l[echo_i] = wetL + echo_lp_r * 0.32f;
        echo_r[echo_i] = wetR + echo_lp_l * 0.32f;
        echo_i = (echo_i + 1) % ECHO_MAX;
        L += echo_lp_l * 0.3f; R += echo_lp_r * 0.3f;

        lr[2 * f]     = tanhf(L * 0.9f);
        lr[2 * f + 1] = tanhf(R * 0.9f);
    }
}
