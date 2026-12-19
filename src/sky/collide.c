#include "sky.h"

static void bullet_hits(ent_t *a) {
    for (int j = 0; j < MAX_ENT && a->type; j++) {
        ent_t *b = &G.ents[j];
        if (!has(b, K_SHOOTABLE)) continue;
        if (overlap(a->x, a->y - 1, a->w, 3, ent_sx(b), b->y, b->w, b->h)) {
            a->type = E_NONE;
            damage(b);
        }
    }
}

static void bomb_caught_in_branches(const ent_t *a) {
    explode(a->x - G.camx, a->y, C_GREEN, RGB(20, 130, 40), 5, 0.6f);
    sky_sfx(SFX_THUD);
}

static void bomb_goes_off(const ent_t *a) {
    explode(a->x - G.camx, a->y, C_ORANGE, C_YELLOW, 8, 1.4f);
    ground_fire(a->x + a->w / 2.0f, a->vx * 0.9f);
}

static void bomb_hits(ent_t *a) {
    for (int j = 0; j < MAX_ENT && a->type; j++) {
        ent_t *b = &G.ents[j];
        if (!has(b, K_GROUND)) continue;
        if (!overlap(a->x, a->y, a->w, a->h, b->x, b->y, b->w, b->h)) continue;
        a->type = E_NONE;
        if (has(b, K_TOUGH)) bomb_caught_in_branches(a);
        else bomb_goes_off(a);
    }
}

// false: it burnt the mission target
static bool fire_burns(ent_t *a) {
    for (int j = 0; j < MAX_ENT && a->type == E_FIRE; j++) {
        ent_t *b = &G.ents[j];
        if (!has(b, K_GROUND) || has(b, K_TOUGH)) continue;
        if (b->burnt == (uint8_t)a->state) continue;
        if (!overlap(a->x, a->y, a->w, a->h, b->x, b->y, b->w, b->h)) continue;
        b->burnt = (uint8_t)a->state;
        damage(b);
        if (G.state != GS_PLAY) return false;
    }
    return true;
}

static void tear_chute(ent_t *c) {
    float wx = c->x + 3 + G.camx, wy = c->y + 8, vx = c->vx + G.speed, vy = c->vy;
    explode(c->x + 5, c->y + 3, C_WHITE, C_RED, 10, 0.8f);
    c->type = E_NONE;
    ent_t *b = spawn_kind(E_PACKAGE, true, wx, wy);
    if (b) { b->vx = vx; b->vy = vy; }
}

static void blow_up_crate(ent_t *c) {
    explode(c->x + 5, c->y + 9, C_YELLOW, C_ORANGE, 20, 1.6f);
    c->type = E_NONE;
}

static void jets_hit_crates(void) {
    for (int i = 0; i < MAX_ENT; i++) {
        ent_t *c = &G.ents[i];
        if (c->type != E_CRATE) continue;
        for (int j = 0; j < MAX_ENT && c->type == E_CRATE; j++) {
            ent_t *jt = &G.ents[j];
            if (jt->type != E_JET || !overlap(jt->x, jt->y, jt->w, jt->h, c->x, c->y, c->w, c->h)) continue;
            boom(jt); jt->type = E_NONE;
            if (jt->y + jt->h <= c->y + 8) tear_chute(c);
            else blow_up_crate(c);
        }
    }
}

static void supply_plane_hits(void) {
    for (int i = 0; i < MAX_ENT; i++) {
        ent_t *m = &G.ents[i];
        if (m->type != E_MOTHER) continue;
        for (int j = 0; j < MAX_ENT && m->type == E_MOTHER; j++) {
            ent_t *b = &G.ents[j];
            if ((b->type != E_BALLOON && b->type != E_BOMBER) || !overlap(m->x, m->y, m->w, m->h, b->x, b->y, b->w, b->h)) continue;
            explode(m->x + m->w / 2.0f, m->y + 3, C_PURPLE, C_ORANGE, 30, 2.0f);
            sky_sfx(SFX_BIGBOOM);
            m->type = E_NONE;
            if (b->type == E_BALLOON) b->type = E_NONE;
        }
    }
}

static void pick_up_crate(ent_t *e) {
    ship_refit();
    sky_sfx(SFX_CRATE);
    add_score(CRATE_PTS);
    explode(ent_sx(e) + 5, e->y + 5, C_CYAN, C_WHITE, 16, 1.5f);
    e->type = E_NONE;
}

static void ship_hits(void) {
    if (!G.alive) return;
    float px = G.px + 2, py = G.py + 1;
    int pw = SHIP_W - 4, ph = SHIP_H - 2;
    for (int i = 0; i < MAX_ENT; i++) {
        ent_t *e = &G.ents[i];
        if (has(e, K_NOHIT)) continue;
        if (!overlap(px, py, pw, ph, ent_sx(e), e->y, e->w, e->h)) continue;
        if (e->type == E_CRATE) { pick_up_crate(e); continue; }
        if (G.shield > 0) {
            if (has(e, K_THREAT) && !e->target) { boom(e); add_score(KINDS[e->type].ram_pts); e->type = E_NONE; }
            continue;
        }
        if (G.invuln > 0) continue;
        if (has(e, K_SPENT)) e->type = E_NONE;
        kill_player();
        return;
    }
}

void collisions(void) {
    for (int i = 0; i < MAX_ENT; i++) {
        ent_t *a = &G.ents[i];
        if (a->type == E_PBULLET) bullet_hits(a);
        else if (has(a, K_BOMB)) bomb_hits(a);
        else if (a->type == E_FIRE && !fire_burns(a)) return;
    }
    jets_hit_crates();
    supply_plane_hits();
    ship_hits();
}
