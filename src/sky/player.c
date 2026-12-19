#include "sky.h"

void ship_place(float y) { G.px = SHIP_X_SLOW; G.thr = 0; G.py = y; }
void ship_refit(void) { G.fuel = FUEL_MAX; G.bombs = BOMBS_MAX; }

void add_score(int pts) {
    G.score += (uint32_t)pts;
    if (!G.demo && G.score > G.hiscore) G.hiscore = G.score;
}

void kill_player(void) {
    if (!G.alive) return;
    G.alive = false;
    sky_sfx(SFX_DIE);
    explode(G.px + SHIP_W / 2, G.py + 3, C_WHITE, C_ORANGE, 40, 2.4f);
    G.lives--;
    G.respawn = RESPAWN_TICKS;
}

static void bay_doors(void) {
    bool want_open = G.alive && G.py >= BOMB_LINE;
    if (want_open && G.bay < BAY_TICKS) G.bay++;
    if (!want_open && G.bay > 0) G.bay--;
}

static void throttle(const input_t *in) {
    if (G.fuel > 0) {
        if (in->right) G.thr += THR_UP;
        else if (in->left) G.thr -= THR_DOWN;
        else G.thr -= THR_COAST;
    } else G.thr -= THR_COAST;
    if (G.thr < 0) G.thr = 0;
    if (G.thr > 1) G.thr = 1;
    G.speed = SPEED_SLOW + (SPEED_FAST - SPEED_SLOW) * G.thr;
}

static void glide_into_the_ground(void) {
    G.pvy += 0.04f;
    G.py += G.pvy;
    if (G.py + SHIP_H >= GROUND_Y) kill_player();
}

// smoothstep
static float ship_x_for_throttle(void) {
    float ez = G.thr * G.thr * (3 - 2 * G.thr);
    return SHIP_X_SLOW + (SHIP_X_FAST - SHIP_X_SLOW) * ez;
}

static void fly(const input_t *in) {
    float old_px = G.px, old_py = G.py;
    if (G.fuel > 0) {
        if (in->up) G.py -= 1.6f * SHIP_X;
        if (in->down) G.py += 1.6f * SHIP_X;
        if (G.py < SHIP_MIN_Y) G.py = SHIP_MIN_Y;
        if (G.py > SHIP_MAX_Y) G.py = SHIP_MAX_Y;
        G.fuel -= FUEL_BURN;
        if (G.fuel < 0) G.fuel = 0;
        G.pvy = G.py - old_py;
    } else glide_into_the_ground();
    G.px = ship_x_for_throttle();
    G.pvx = G.px - old_px;
}

static void drop_bomb(void) {
    ent_t *b = spawn_kind(E_BOMB, true, G.camx + G.px + 7, G.py + SHIP_H);
    if (b) { b->vx = G.speed + G.pvx; b->vy = 0.4f + G.pvy; G.bombs--; sky_sfx(SFX_BOMB); }   // climb + release tosses it
    G.cooldown = BOMB_COOLDOWN;
}

static void fire_gun(void) {
    ent_t *b = spawn_kind(E_PBULLET, false, G.px + SHIP_W, G.py + 3);
    if (b) { b->vx = BULLET_SPEED; b->t = BULLET_TICKS; G.fuel -= FUEL_SHOT; sky_sfx(SFX_GUN); }
    G.cooldown = GUN_COOLDOWN;
}

static void fire(const input_t *in) {
    if (G.cooldown > 0) G.cooldown--;
    if (!in->a || G.cooldown != 0 || G.fuel <= 0) return;
    if (G.bay == 0) fire_gun();
    else if (G.bombs > 0) drop_bomb();
}

static void shield(const input_t *in) {
    if (in->b && !G.prev.b && G.shield == 0 && G.fuel >= SHIELD_COST) {
        G.shield = SHIELD_TICKS;
        sky_sfx(SFX_SHIELD);
        G.fuel -= SHIELD_COST;
    }
}

void ship_control(const input_t *in) {
    bay_doors();
    if (!G.alive) { G.speed += (SPEED_SLOW - G.speed) * 0.1f; return; }
    throttle(in);
    fly(in);
    fire(in);
    shield(in);
}

void ship_victory_run(void) {
    if (!G.alive || G.py <= -SHIP_H - 4) return;
    if (G.bay > 0) G.bay--;
    G.pvy -= 0.09f * AIR_X2; if (G.pvy < -3.5f * AIR_X2) G.pvy = -3.5f * AIR_X2;
    if (G.timer < 105) { G.pvx += 0.12f * AIR_X2; if (G.pvx > 5.0f * AIR_X2) G.pvx = 5.0f * AIR_X2; }
    G.py += G.pvy; G.px += G.pvx;
    if (G.px > SCR_W + 4) G.py = -SHIP_H - 10;
    explode(G.px - 1, G.py + 3, C_YELLOW, C_ORANGE, 1, 0.4f);
}

static void clear_threats_away(void) {
    for (int i = 0; i < MAX_ENT; i++)
        if (has(&G.ents[i], K_SPENT)) G.ents[i].type = E_NONE;
}

void ship_respawn_tick(void) {
    if (G.alive || --G.respawn > 0) return;
    if (G.lives <= 0) { G.state = GS_OVER; G.timer = OVER_TICKS; sky_sfx(SFX_OVER); hs_insert(); return; }
    G.alive = true; ship_place(30); G.pvy = 0; G.bay = 0; G.invuln = RESPAWN_SAFE;
    ship_refit();
    clear_threats_away();
}
