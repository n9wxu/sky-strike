#include "sky.h"
#include <string.h>

static hs_t hs[NHS] = { {20000, 4, 0}, {15000, 3, 0}, {10000, 2, 0}, {5000, 1, 0}, {2500, 0, 0} };
const hs_t *const high_scores = hs;

void hs_insert(void) {
    if (G.score == 0) return;
    int k = NHS;
    while (k > 0 && G.score > hs[k - 1].score) k--;
    if (k >= NHS) return;
    memmove(&hs[k + 1], &hs[k], (NHS - 1 - k) * sizeof hs[0]);
    hs[k].score = G.score; hs[k].level = (uint8_t)G.level; hs[k].loop = (uint8_t)G.loop;
    G.hiscore = hs[0].score;
}

void to_title(void) {
    G.demo = false;
    clear_world();
    G.state = GS_TITLE; G.idle = 0;
    G.alive = true; ship_place(60);
}

void attract_page(int st, int ticks) {
    G.demo = false;
    clear_world();
    G.state = st; G.timer = ticks;
    G.alive = false; G.speed = SPEED_SLOW;
}

void demo_start(int lvl) {
    G.demo = true;
    G.score = 0; G.lives = 1; G.loop = 0;
    start_level(lvl);
}

void demo_next(void) {
    if (G.level < NLEVELS - 1) demo_start(G.level + 1);
    else attract_page(GS_LOGO, LOGO_TICKS);
}

// NULL: open ground
static const ent_t *predict_bomb(float *impact_x) {
    float bx = G.camx + G.px + 7, by = G.py + SHIP_H, vx = G.speed + G.pvx, vy = 0.4f + G.pvy;
    for (int t = 1; t < 90; t++) {
        vx *= 0.992f; vy += 0.12f; bx += vx; by += vy;
        for (int i = 0; i < MAX_ENT; i++) {
            const ent_t *e = &G.ents[i];
            if (!has(e, K_GROUND)) continue;
            float ex = e->x + e->vx * t;              // moving tanks
            if (bx + 4 > ex && bx < ex + e->w && by + 4 >= e->y) { *impact_x = bx; return e; }
        }
        if (by + 4 >= GROUND_Y) { *impact_x = bx; return NULL; }
    }
    *impact_x = bx;
    return NULL;
}

void demo_pilot(input_t *in) {
    memset(in, 0, sizeof *in);
    if (!G.alive) return;
    float want_y = 44, want_x = 46;
    const ent_t *aim = NULL; float aim_d = 1e9f;
    bool tower_ahead = false;
    for (int i = 0; i < MAX_ENT; i++) {
        const ent_t *e = &G.ents[i];
        if (e->type == E_NONE) continue;
        float sx = ent_sx(e), dx = sx - G.px;
        if (e->type == E_TOWER && dx > -SHIP_W - 2 && dx < 46) tower_ahead = true;
        if (has(e, K_WORTH) && e->world && dx > -10 && dx < 150) {
            float d = dx + (e->target ? -80 : 0);
            if (d < aim_d) { aim_d = d; aim = e; }
        }
        if (has(e, K_THREAT)) {
            float dy = e->y + e->h / 2.0f - (G.py + 3);
            if (dx > -6 && dx < 26 && dy > -10 && dy < 10 && G.shield == 0 && G.fuel > SHIELD_COST) in->b = true;
            if ((e->type == E_JET || e->type == E_BOMBER || e->type == E_BALLOON) && dx > 0 && dx < 200 && G.bay == 0 &&
                dy > -4 && dy < 4) in->a = (G.frame & 1) != 0;
            if ((e->type == E_JET || e->type == E_BOMBER) && dx > 20 && dx < 200 && !aim) want_y = e->y + e->h / 2.0f - 3;
        }
    }
    if (aim) {
        want_y = BOMB_LINE + 4;
        if (tower_ahead) want_y = BOMB_LINE - 14;     // the doors stay open a moment
        float ix;
        const ent_t *hit = predict_bomb(&ix);
        bool good = hit == aim || (!hit && ix > aim->x - 22 && ix < aim->x + aim->w);   // the fire slides into it
        if (hit && has(hit, K_TOUGH)) good = false;
        if (good && G.bay > 0) in->a = true;
        if (ix < aim->x - 10) want_x = G.px + 20; else if (ix > aim->x + aim->w) want_x = G.px - 20;
        else want_x = G.px;
    } else if (tower_ahead && G.py > BOMB_LINE - 12) {
        want_y = BOMB_LINE - 14;
    }
    if (want_y < SHIP_MIN_Y + 4) want_y = SHIP_MIN_Y + 4;
    if (G.py < want_y - 2) in->down = true; else if (G.py > want_y + 2) in->up = true;
    if (G.px < want_x - 3) in->right = true; else if (G.px > want_x + 3) in->left = true;
}
