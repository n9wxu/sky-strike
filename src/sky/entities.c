#include "sky.h"
#include "sprites.h"
#include <string.h>
#include <math.h>

ent_t *spawn(int type, bool world, float x, float y, int w, int h) {
    for (int i = 0; i < MAX_ENT; i++) {
        if (G.ents[i].type == E_NONE) {
            ent_t *e = &G.ents[i];
            memset(e, 0, sizeof *e);
            e->type = (uint8_t)type; e->world = world; e->x = x; e->y = y; e->w = (int16_t)w; e->h = (int16_t)h;
            e->hp = KINDS[type].hp ? KINDS[type].hp : 1;
            return e;
        }
    }
    return NULL;
}

ent_t *spawn_kind(int type, bool world, float x, float y) {
    const kind_t *k = &KINDS[type];
    if (k->spr) return spawn(type, world, x, y, spr_w(k->spr), k->spr->h);
    return spawn(type, world, x, y, k->w, k->h);
}

ent_t *spawn_on_ground(int type, float wx) {
    const kind_t *k = &KINDS[type];
    int h = k->spr ? k->spr->h : k->h;
    ent_t *e = spawn_kind(type, true, wx, GROUND_Y - h);
    if (e && k->spawned) k->spawned(e);
    return e;
}

void clear_world(void) {
    memset(G.ents, 0, sizeof G.ents);
    memset(G.parts, 0, sizeof G.parts);
}

int count_type(int type) {
    int n = 0;
    for (int i = 0; i < MAX_ENT; i++) n += G.ents[i].type == type;
    return n;
}

float ent_sx(const ent_t *e) { return e->world ? e->x - G.camx : e->x; }

bool overlap(float ax, float ay, int aw, int ah, float bx, float by, int bw, int bh) {
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

void boom(const ent_t *e) {
    sky_sfx(SFX_BOOM);
    explode(ent_sx(e) + e->w / 2.0f, e->y + e->h / 2.0f, C_ORANGE, C_YELLOW, 14 + e->w / 2, 1.8f);
}

bool damage(ent_t *e) {
    e->flash = 4;
    if (--e->hp > 0) return false;
    if (e->target) { target_destroyed(e); e->type = E_NONE; return true; }
    boom(e);
    add_score(KINDS[e->type].pts);
    e->type = E_NONE;
    return true;
}

void ground_fire(float wx_center, float vx) {
    ent_t *f = spawn_kind(E_FIRE, true, wx_center - FIRE_W / 2.0f, GROUND_Y - FIRE_H);
    if (!f) return;
    f->vx = vx; f->t = FIRE_TICKS;
    if (++G.fire_id == 0) G.fire_id = 1;
    f->state = G.fire_id;
    sky_sfx(SFX_BOOM);
}

// aimed T ticks ahead of the ship
static void fire_flak(ent_t *src, float speedmul) {
    const float T = 34.0f;
    float sx = src->x + src->w / 2.0f, sy = src->y;
    float tx = G.camx + G.px + SHIP_W / 2.0f + G.speed * T;
    float ty = G.py + 3 + rndf(-10, 10);
    tx += rndf(-14, 14);
    ent_t *f = spawn_kind(E_FLAK, true, sx, sy);
    sky_sfx(SFX_FLAK);
    if (f) { f->vx = (tx - sx) / T * speedmul; f->vy = (ty - sy) / T * speedmul; f->t = (int16_t)(T / speedmul + 6); }
}

static bool bomb_coming_down_on(const ent_t *e) {
    for (int k = 0; k < MAX_ENT; k++) {
        const ent_t *b = &G.ents[k];
        if (has(b, K_BOMB) && b->x > e->x - 20 && b->x < e->x + e->w + 10 && b->y > 70) return true;
    }
    return false;
}

// below SPEED_FAST, so full throttle catches it
static float tank_top_speed(const ent_t *e) {
    const level_t *L = LV();
    float top = L->tank_speed * diff();
    if (top > SPEED_FAST - 0.12f) top = SPEED_FAST - 0.12f;
    if (L->tank_dodges && bomb_coming_down_on(e)) top *= 1.2f;
    return top;
}

static void launch_guided_missile(ent_t *e) {
    float s = e->x - G.camx;
    if (s > 0 && s < SCR_W - 10 && G.alive) {
        ent_t *m = spawn_kind(E_GMISSILE, false, s + e->w - 7, e->y - 1);
        if (m) { m->vx = -0.6f; m->vy = -GM_SPEED; m->t = GM_FUEL; sky_sfx(SFX_JET); }
    }
    e->t = GM_RELOAD;
}

// holds station TANK_LEAD ahead of the ship, changing speed only by TANK_ACCEL
static void update_tank(ent_t *e) {
    float sx = ent_sx(e);
    float top = tank_top_speed(e);
    float want_sx = G.px + TANK_LEAD;
    if (want_sx > SCR_W - 30) want_sx = SCR_W - 30;
    float ship_v = G.speed + G.pvx;
    float want_v = ship_v + (want_sx - sx) * 0.02f;
    if (want_v > top) want_v = top;
    if (want_v < -TANK_REV) want_v = -TANK_REV;
    float dv = want_v - e->vx;
    if (dv > TANK_ACCEL) dv = TANK_ACCEL;
    if (dv < -TANK_ACCEL) dv = -TANK_ACCEL;
    e->vx += dv;
    e->x += e->vx;
    if (e->x < G.camx - 30) e->x = G.camx - 30;
    if (LV()->missile_tank && --e->t <= 0) launch_guided_missile(e);
}

static void minitank_spawned(ent_t *e) { e->vx = -0.4f; e->t = (int16_t)rndi(30, 90); }
static void update_minitank(ent_t *e) {
    float sx = ent_sx(e);
    e->x += e->vx;
    if (--e->t <= 0) {
        if (sx > 20 && sx < SCR_W && G.alive) fire_flak(e, 0.9f);
        e->t = (int16_t)rndi(70, 140);
    }
}

static void update_icbm(ent_t *e) {
    float rel = ent_sx(e) - G.px;
    if (LV()->icbms && rel > 0 && rel < 100 && G.alive && rndi(0, 50) == 0) { e->type = E_ICBM_UP; e->vy = -0.3f; }
}
static void update_icbm_up(ent_t *e) {
    e->vy -= 0.10f;
    e->y += e->vy;
    if ((G.frame & 1) == 0)
        explode(ent_sx(e) + 3, e->y + e->h, C_ORANGE, C_SMOKE, 1, 0.5f);
    if (e->y + e->h < 0) e->type = E_NONE;
}

// turns at most GM_TURN a tick, so a late dodge beats it
static void steer_at_ship(ent_t *e) {
    float dx = G.px + SHIP_W / 2.0f - e->x, dy = G.py + 3 - e->y;
    float dl = sqrtf(dx * dx + dy * dy) + 0.001f;
    float vl = sqrtf(e->vx * e->vx + e->vy * e->vy) + 0.001f;
    float ux = e->vx / vl, uy = e->vy / vl;
    float cross = ux * dy / dl - uy * dx / dl;
    float turn = G.alive ? (cross > GM_TURN ? GM_TURN : cross < -GM_TURN ? -GM_TURN : cross) : 0;
    float nx = ux - uy * turn, ny = uy + ux * turn;
    float nl = sqrtf(nx * nx + ny * ny);
    e->vx = nx / nl * GM_SPEED; e->vy = ny / nl * GM_SPEED;
    if (G.frame & 1) explode(e->x - e->vx, e->y - e->vy, C_ORANGE, C_SMOKE, 1, 0.3f);
}

static void fall(ent_t *e) {
    e->vy += 0.12f;
    e->vx *= 0.98f;
}

static void update_gmissile(ent_t *e) {
    if (e->t > 0) { e->t--; steer_at_ship(e); }
    else fall(e);
    e->x += e->vx; e->y += e->vy;
    if (e->y + e->h >= GROUND_Y) { boom(e); e->type = E_NONE; }
}

static void update_jet(ent_t *e) {
    e->x += e->vx;
    if (LV()->jets_shoot && e->t > 0 && --e->t == 0 && e->x > G.px + 30) {
        ent_t *b = spawn_kind(E_EBULLET, false, e->x - 4, e->y + 2);
        if (b) { b->vx = -5.5f; b->vy = (G.py + 3 - e->y) / 40.0f; sky_sfx(SFX_FLAK); }
    }
}

static void drop_balloon(ent_t *e) {
    if (count_type(E_BALLOON) < BALLOONS_MAX) {
        ent_t *m = spawn_kind(E_BALLOON, false, e->x + 6, e->y + 5);
        if (m) { m->vx = -0.3f; m->vy = 0.3f; m->t = GAME_FPS * 12; }
    }
    e->t = (int16_t)rndi(60, 100);
}

// state 1: overtaking the ship again
static void update_bomber(ent_t *e) {
    if (e->state == 0 && e->aux < BOMBER_RETURNS && G.alive && e->x + e->w < G.px - 4) { e->state = 1; e->aux++; }
    if (e->state == 1) {
        e->vx += 0.12f; if (e->vx > 2.8f) e->vx = 2.8f;
        if (e->x > G.px + SHIP_W + 50) e->state = 0;
    } else if (e->vx > -0.9f * AIR_X2) {
        e->vx -= 0.08f;
    }
    e->x += e->vx;
    if (--e->t <= 0 && e->x < SCR_W - 10 && e->x > 0) drop_balloon(e);
}

static void drift_after_ship(ent_t *e) {
    float dx = G.px + SHIP_W / 2.0f - (e->x + e->w / 2.0f), dy = G.py - e->y;
    e->vx += dx > 0 ? 0.012f : -0.012f;
    e->vy += dy > 0 ? 0.010f : -0.010f;
    if (e->vx > 0.6f) e->vx = 0.6f;
    if (e->vx < -0.8f) e->vx = -0.8f;
    if (e->vy > 0.45f) e->vy = 0.45f;
    if (e->vy < -0.45f) e->vy = -0.45f;
}

static float bob(const ent_t *e) {
    int i = (int)(e - G.ents);
    return ((G.frame + i * 13) % 80) < 40 ? 0.25f : -0.25f;
}

static void update_balloon(ent_t *e) {
    if (e->t > 0 && G.alive) { e->t--; drift_after_ship(e); }
    else { e->vy -= 0.02f; e->vx = -0.6f; }
    e->x += e->vx;
    e->y += e->vy + bob(e);
    if (e->y + e->h > GROUND_Y - 2) { e->y = GROUND_Y - 2 - e->h; e->vy = -0.2f; }
}

static void update_mother(ent_t *e) {
    e->x += e->vx;
    if (e->t > 0 && e->x < e->t) {
        ent_t *c = spawn_kind(E_CRATE, false, e->x + 6, e->y + e->h);
        if (c) { c->vx = -0.35f; c->vy = 0.38f; }
        e->t = 0;
    }
}

static bool crate_landed(const ent_t *e, float wx) {
    if (e->y + e->h >= GROUND_Y) return true;
    for (int k = 0; k < MAX_ENT; k++) {
        const ent_t *g = &G.ents[k];
        if (has(g, K_GROUND) && overlap(wx + 2, e->y + 7, e->w - 4, 4, g->x, g->y, g->w, g->h)) return true;
    }
    return false;
}

static void update_crate(ent_t *e) {
    float sx = ent_sx(e);
    e->x += e->vx; e->y += e->vy;
    float wx = e->x + G.camx;
    if (crate_landed(e, wx)) {
        explode(sx + 5, e->y + e->h, C_ORANGE, C_YELLOW, 16, 1.6f);
        ground_fire(wx + e->w / 2.0f, (e->vx + G.speed) * 0.5f);
        e->type = E_NONE;
    }
}

static void update_pbullet(ent_t *e) {
    e->x += e->vx;
    if (--e->t <= 0) e->type = E_NONE;
}

static void update_ebullet(ent_t *e) { e->x += e->vx; e->y += e->vy; }

static void update_bomb(ent_t *e) {
    e->vx *= 0.992f;
    e->vy += 0.12f;
    e->x += e->vx; e->y += e->vy;
    e->t++;
    if (e->y + e->h >= GROUND_Y) {
        explode(e->x + e->w / 2.0f - G.camx, GROUND_Y - 1, C_YELLOW, RGB(140, 80, 30), 10, 1.4f);
        ground_fire(e->x + e->w / 2.0f, e->vx * 0.9f);
        e->type = E_NONE;
    }
}

static void update_fire(ent_t *e) {
    e->vx *= 0.95f;
    e->x += e->vx;
    if ((G.frame & 3) == 0)
        explode(e->x + rndf(0, e->w) - G.camx, GROUND_Y - rndf(2, 8) * e->t / FIRE_TICKS, RGB(110, 110, 120), C_ORANGE, 1, 0.3f);
    if (--e->t <= 0) e->type = E_NONE;
}

static void update_flak(ent_t *e) {
    e->x += e->vx; e->y += e->vy;
    if (--e->t <= 0) { explode(e->x - G.camx, e->y, C_WHITE, RGB(160, 160, 160), 6, 0.9f); e->type = E_NONE; }
}

// mission targets score TARGET_PTS instead
const kind_t KINDS[E_COUNT] = {
    [E_NONE]     = {.flags = K_NOHIT},
    [E_TREE]     = {.flags = K_GROUND | K_TOUGH, .spr = &SPR_TREE, .pts = 10},
    [E_CACTUS]   = {.flags = K_GROUND | K_TOUGH, .spr = &SPR_CACTUS, .pts = 10},
    [E_HOUSE]    = {.flags = K_GROUND | K_WORTH, .spr = &SPR_HOUSE, .pts = 30},
    [E_TOWER]    = {.flags = K_GROUND | K_WORTH, .w = 7, .h = TOWER_H, .pts = 50},
    [E_ICBM]     = {.flags = K_GROUND | K_WORTH, .w = 7, .h = 24, .pts = 100, .update = update_icbm},
    [E_MINITANK] = {.flags = K_GROUND | K_WORTH, .spr = &SPR_MINITANK, .pts = 200, .update = update_minitank, .spawned = minitank_spawned},
    [E_RADAR]    = {.flags = K_GROUND | K_WORTH, .spr = &SPR_RADAR1},
    [E_BIGICBM]  = {.flags = K_GROUND | K_WORTH, .w = 11, .h = 36, .hp = 2},
    [E_HQ]       = {.flags = K_GROUND | K_WORTH, .spr = &SPR_HQ, .hp = 3},
    [E_TANK]     = {.flags = K_GROUND | K_WORTH, .spr = &SPR_TANK, .update = update_tank},
    [E_ICBM_UP]  = {.flags = K_SHOOTABLE | K_THREAT | K_WORTH, .w = 7, .h = 24, .pts = 150, .ram_pts = 20, .update = update_icbm_up},
    [E_JET]      = {.flags = K_SHOOTABLE | K_THREAT, .spr = &SPR_JET, .pts = 100, .ram_pts = 100, .update = update_jet},
    [E_BOMBER]   = {.flags = K_SHOOTABLE | K_THREAT, .spr = &SPR_BOMBER, .hp = 2, .pts = 150, .ram_pts = 20, .update = update_bomber},
    [E_BALLOON]  = {.flags = K_SHOOTABLE | K_THREAT | K_SPENT, .spr = &SPR_BALLOON, .pts = 20, .ram_pts = 20, .update = update_balloon},
    [E_MOTHER]   = {.flags = K_NOHIT, .spr = &SPR_MOTHER, .update = update_mother},
    [E_CRATE]    = {.flags = K_SHOOTABLE, .spr = &SPR_CRATE, .pts = 0, .update = update_crate},
    [E_PBULLET]  = {.flags = K_NOHIT, .w = 6, .h = 1, .update = update_pbullet},
    [E_BOMB]     = {.flags = K_NOHIT | K_BOMB, .w = 4, .h = 4, .update = update_bomb},
    [E_PACKAGE]  = {.flags = K_NOHIT | K_BOMB, .w = 5, .h = 3, .update = update_bomb},
    [E_FLAK]     = {.flags = K_THREAT | K_SPENT, .w = 2, .h = 2, .ram_pts = 20, .update = update_flak},
    [E_EBULLET]  = {.flags = K_SHOOTABLE | K_THREAT | K_SPENT, .w = 4, .h = 1, .pts = 20, .ram_pts = 20, .update = update_ebullet},
    [E_FIRE]     = {.flags = K_NOHIT, .w = FIRE_W, .h = FIRE_H, .update = update_fire},
    [E_GMISSILE] = {.flags = K_SHOOTABLE | K_THREAT | K_SPENT, .w = 3, .h = 3, .pts = 50, .ram_pts = 20, .update = update_gmissile},
};

static bool off_screen(const ent_t *e) {
    float sx = ent_sx(e);
    return sx + e->w < -40 || sx > SCR_W + 80 || e->y > SCR_H + 10 || e->y < -60;
}

static void target_comes_round_again(void) {
    G.target_up = false;
    G.target_due = G.camx + TARGET_RETRY;
}

void update_entities(void) {
    for (int i = 0; i < MAX_ENT; i++) {
        ent_t *e = &G.ents[i];
        if (e->type == E_NONE) continue;
        if (e->flash) e->flash--;
        if (KINDS[e->type].update) KINDS[e->type].update(e);
        if (e->type == E_NONE) continue;

        if (off_screen(e)) {
            if (e->target) target_comes_round_again();
            e->type = E_NONE;
        }
    }
}
