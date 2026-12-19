#include "sky.h"
#include "music.h"

static bool quiet;
void sound_quiet(bool q) { quiet = q; }
void sky_sfx(int id) { if (!quiet) sfx(id); }

static bool ship_flying_a_mission(void) {
    return !G.demo && (G.state == GS_PLAY || G.state == GS_CLEAR) && G.alive && G.py > -SHIP_H;
}

void sound_engine(void) { sfx_engine(G.speed, G.bay > 0, ship_flying_a_mission()); }
void sound_engine_off(void) { sfx_engine(0, false, false); }

// NULL: the jingles play alone
static const tune_t *tune_now(void) {
    if (G.demo) return NULL;
    switch (G.state) {
    case GS_TITLE: return &SKY_TITLE;
    case GS_PLAY:  return SKY_MISSION[G.level];
    case GS_WIN:   return &SKY_WIN;
    default:       return NULL;
    }
}
void sound_music(bool leaving) { music(leaving ? NULL : tune_now()); }
