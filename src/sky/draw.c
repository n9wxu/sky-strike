#include "draw.h"
#include <math.h>

uint16_t fuel_colour(void) { return G.fuel > FUEL_MAX / 3 ? C_GREEN : G.fuel > FUEL_MAX / 8 ? C_YELLOW : C_RED; }
int fuel_bar_w(void) { return (G.fuel * 50) / FUEL_MAX; }
bool fuel_bar_shown(void) { return G.fuel > 0 && (G.fuel > FUEL_MAX / 8 || (G.frame & 8)); }
bool shield_bright(void) { return G.shield > 8 || (G.frame & 2); }
int bay_door_steps(int bay) { return (bay * 3 + BAY_TICKS - 1) / BAY_TICKS; }
int star_x(int i, int cam) { return ((G.stars[i].x - cam / (4 - G.stars[i].layer)) % SCR_W + SCR_W) % SCR_W; }

// flat at release, nose-down after 22 ticks
void bomb_heading(int age, float *c, float *s) {
    float a = age / 22.0f; if (a > 1) a = 1;
    float dx = 1.0f - a, dy = a, n = sqrtf(dx * dx + dy * dy);
    *c = dx / n; *s = dy / n;
}

void draw_tower(int x, int y, int h, uint16_t tint) {
    if (HD) { draw_tower_hd(x, y, h, tint); return; }
    uint16_t c1 = tint ? tint : C_RED, c2 = tint ? tint : RGB(230, 230, 230);
    for (int j = 2; j < h; j++) {
        uint16_t c = ((j / 6) & 1) ? c2 : c1;
        int half = 1 + (j * 2) / h;    // widens toward the base
        pset(x + 3 - half, y + j, c);
        pset(x + 3 + half, y + j, c);
        if (j % 6 == 0) for (int i = -half; i <= half; i++) pset(x + 3 + i, y + j, c);
        else if ((j + (j / 6)) % 3 == 0) pset(x + 3, y + j, c);
    }
    pset(x + 3, y + 1, c2);
    pset(x + 3, y, (G.frame & 16) ? RGB(255, 40, 40) : RGB(90, 0, 0));
}

void draw_icbm(int x, int y, int w, int h, uint16_t tint, bool big) {
    if (HD) { draw_icbm_hd(x, y, w, h, tint, big); return; }
    int cx = x + w / 2;
    int body = big ? 2 : 1;
    for (int j = 0; j < h; j++) {
        int hw = j < 3 ? j / 2 : body;          // nose taper
        uint16_t c;
        if (j < 4) c = C_RED;
        else if (j % 7 == 3) c = big ? C_YELLOW : C_BLUE;
        else c = RGB(235, 235, 235);
        if (j >= h - 5) hw = body + 1 + (j - (h - 5)) / 2; // fins
        for (int i = -hw; i <= hw; i++) {
            uint16_t cc = c;
            if (j >= h - 5 && (i == -hw || i == hw)) cc = C_STEEL;
            pset(cx + i, y + j, tint ? tint : cc);
        }
    }
}

static void draw_bomb(int cx, int cy, int age) {
    if (HD) { draw_bomb_hd(cx, cy, age); return; }
    float c, s;
    bomb_heading(age, &c, &s);
    for (int py = -5; py <= 5; py++)
        for (int px = -5; px <= 5; px++) {
            float lx = px * c + py * s, ly = -px * s + py * c;   // along / across the bomb
            float al = ly < 0 ? -ly : ly;
            uint16_t col = 0;
            if (lx >= -1.5f && lx <= 2.5f && al <= (lx > 1.5f ? 0.6f : 1.2f))
                col = lx > 1.0f ? C_ORANGE : RGB(170, 170, 185);   // nose / body
            else if (lx >= -2.5f && lx < -1.5f && al <= 0.5f) col = C_STEEL;   // tail stem
            else if (lx >= -3.5f && lx < -2.5f && al <= 1.6f) col = C_ORANGE;    // fins
            if (col) pset(cx + px, cy + py, col);
        }
}

static void draw_fire(const ent_t *e, int sx) {
    if (HD) { draw_fire_hd(e, sx); return; }
    float k = (float)e->t / FIRE_TICKS;
    for (int i = 0; i < e->w; i++) {
        uint32_t h32 = (uint32_t)(i * 2654435761u) ^ (G.frame * 40503u) ^ ((uint32_t)e->state << 20);
        h32 ^= h32 >> 13;
        int edge = i < 3 ? i : e->w - 1 - i < 3 ? e->w - 1 - i : 3;     // lower at the ends
        int h = (int)((FIRE_H - 3 + (int)(h32 % 4)) * k * (0.55f + 0.15f * edge));
        for (int j = 0; j < h; j++) {
            int y = GROUND_Y - 1 - j;
            uint16_t col = j < h / 3 ? C_WHITE : j < (2 * h) / 3 ? C_YELLOW : C_ORANGE;
            if (k < 0.4f && j >= h / 3) col = C_RED;       // dying embers
            pset(sx + i, y, col);
        }
    }
}

// tint: a hit's flash, or 0
static void art_tower(const ent_t *e, int sx, int y, uint16_t tint) { draw_tower(sx, y, e->h, tint); }
static void art_radar(const ent_t *e, int sx, int y, uint16_t tint) {
    draw_sprite(((G.frame / 20) & 1) ? &SPR_RADAR2 : &SPR_RADAR1, sx, y, false, tint);
}
static void art_icbm(const ent_t *e, int sx, int y, uint16_t tint) { draw_icbm(sx, y, e->w, e->h, tint, false); }
static void art_bigicbm(const ent_t *e, int sx, int y, uint16_t tint) {
    draw_icbm(sx, y, e->w, e->h, tint, true);
    if (HD) draw_launch_pad_hd(sx, e->w);
    else fill_rect(sx - 4, GROUND_Y - 2, e->w + 8, 2, C_STEEL);
}
static void art_tank(const ent_t *e, int sx, int y, uint16_t tint) {
    draw_sprite(tank_sprite(), sx, y, false, tint);
}
static void art_balloon(const ent_t *e, int sx, int y, uint16_t tint) {
    draw_sprite(&SPR_BALLOON, sx, y, false, tint);
    if (!((G.frame / 3) & 1)) return;
    if (HD) draw_balloon_burner_hd(sx, y);
    else pset(sx + 4, y + 7, C_YELLOW);
}
static void art_gmissile(const ent_t *e, int sx, int y, uint16_t tint) {
    if (HD) { draw_missile_hd(e, sx, y); return; }
    float vl = sqrtf(e->vx * e->vx + e->vy * e->vy) + 0.001f, ux = e->vx / vl, uy = e->vy / vl;
    for (int k = 0; k < 5; k++) pset(sx + 1 + (int)(ux * (k - 2)), y + 1 + (int)(uy * (k - 2)), k == 4 ? C_RED : RGB(230, 230, 230));
    if (e->t > 0) pset(sx + 1 - (int)(ux * 4), y + 1 - (int)(uy * 4), (G.frame & 1) ? C_YELLOW : C_ORANGE);
}
static void bullet(const ent_t *e, int sx, int y, uint16_t c) {
    if (HD) draw_bullet_hd(sx, y, e->w, c);
    else fill_rect(sx, y, e->w, 1, c);
}
static void art_pbullet(const ent_t *e, int sx, int y, uint16_t tint) { bullet(e, sx, y, C_YELLOW); }
static void art_ebullet(const ent_t *e, int sx, int y, uint16_t tint) { bullet(e, sx, y, RGB(255, 60, 200)); }
static void art_bomb(const ent_t *e, int sx, int y, uint16_t tint) { draw_bomb(sx + e->w / 2, y + e->h / 2, e->t); }
static void art_package(const ent_t *e, int sx, int y, uint16_t tint) {
    if (HD) { draw_package_hd(sx, y); return; }
    fill_rect(sx, y, 5, 3, RGB(140, 80, 30));
    pset(sx + 1, y + 1, C_YELLOW); pset(sx + 3, y + 1, C_YELLOW);
}
static void art_fire(const ent_t *e, int sx, int y, uint16_t tint) { draw_fire(e, sx); }
static void art_flak(const ent_t *e, int sx, int y, uint16_t tint) {
    if (HD) draw_flak_hd(sx, y);
    else fill_rect(sx, y, 2, 2, (G.frame & 2) ? C_WHITE : RGB(255, 60, 30));
}

// layer: 0 scenery, 1 tanks, 2 fires; then everything in screen coordinates
typedef struct {
    const sprite_t *spr;
    void (*draw)(const ent_t *e, int sx, int y, uint16_t tint);
    uint8_t layer;
} art_t;
static const art_t ART[E_COUNT] = {
    [E_TREE] = {.spr = &SPR_TREE}, [E_HOUSE] = {.spr = &SPR_HOUSE}, [E_CACTUS] = {.spr = &SPR_CACTUS}, [E_HQ] = {.spr = &SPR_HQ},
    [E_TOWER] = {.draw = art_tower}, [E_RADAR] = {.draw = art_radar},
    [E_ICBM] = {.draw = art_icbm}, [E_ICBM_UP] = {.draw = art_icbm}, [E_BIGICBM] = {.draw = art_bigicbm},
    [E_TANK] = {.draw = art_tank, .layer = 1}, [E_MINITANK] = {.spr = &SPR_MINITANK, .layer = 1},
    [E_JET] = {.spr = &SPR_JET}, [E_BOMBER] = {.spr = &SPR_BOMBER}, [E_BALLOON] = {.draw = art_balloon},
    [E_MOTHER] = {.spr = &SPR_MOTHER}, [E_CRATE] = {.spr = &SPR_CRATE}, [E_GMISSILE] = {.draw = art_gmissile},
    [E_PBULLET] = {.draw = art_pbullet}, [E_EBULLET] = {.draw = art_ebullet},
    [E_BOMB] = {.draw = art_bomb}, [E_PACKAGE] = {.draw = art_package},
    [E_FIRE] = {.draw = art_fire, .layer = 2}, [E_FLAK] = {.draw = art_flak},
};

static void draw_entity(const ent_t *e) {
    int sx = (int)(ent_sx(e) + 0.5f), y = (int)(e->y + 0.5f);
    uint16_t tint = e->flash ? C_WHITE : 0;
    const art_t *a = &ART[e->type];
    if (a->spr) draw_sprite(a->spr, sx, y, false, tint);
    else if (a->draw) a->draw(e, sx, y, tint);
}

void draw_entities(void) {
    for (int layer = 0; layer < 3; layer++)
        for (int i = 0; i < MAX_ENT; i++) {
            const ent_t *e = &G.ents[i];
            if (e->type != E_NONE && e->world && ART[e->type].layer == layer) draw_entity(e);
        }
    for (int i = 0; i < MAX_ENT; i++)
        if (G.ents[i].type != E_NONE && !G.ents[i].world) draw_entity(&G.ents[i]);
}

void draw_ship(int x, int y, int bay) {
    draw_sprite(&SPR_SHIP, x, y, false, 0);
    if (HD) { draw_ship_hd(x, y, bay); return; }
    pset(x - 1, y + 3, (G.frame & 2) ? C_YELLOW : C_ORANGE);
    if (G.frame & 1) pset(x - 2, y + 3, C_ORANGE);
    int n = bay_door_steps(bay);
    for (int i = 0; i < n; i++) {
        pset(x + 7 - i / 2, y + 6 + i, C_ORANGE);
        pset(x + 10 + i / 2, y + 6 + i, C_ORANGE);
    }
}

void draw_shield(int x, int y) {
    if (HD) { draw_shield_hd(x, y); return; }
    int cx = x + SHIP_W / 2, cy = y + 3, rx = 13, ry = 7;
    uint16_t c = shield_bright() ? C_CYAN : C_BLUE;
    for (int i = -rx; i <= rx; i++) {
        int t = (rx * rx - i * i) * ry * ry;  // (dy)^2 * rx^2
        int dy = 0;
        while ((dy + 1) * (dy + 1) * rx * rx <= t) dy++;
        if (((i + (int)G.frame) & 3) == 0) continue;  // shimmer
        pset(cx + i, cy - dy, c);
        pset(cx + i, cy + dy, c);
    }
}

void draw_bomb_line(void) {
    if (HD) { draw_bomb_line_hd(); return; }
    for (int y = BOMB_LINE; y < BOMB_LINE + 3; y++) pset(0, y, C_ORANGE);
}

void draw_ground(void) {
    const level_t *L = (G.state == GS_TITLE || attract_screen()) ? &LEVELS[0] : LV();
    int cam = (int)G.camx;
    if (HD) { draw_ground_hd(L, cam); return; }
    for (int x = 0; x < SCR_W; x++) {
        int wx = x + cam;
        uint16_t top = ((wx >> 2) & 1) ? L->g1 : L->g2;
        pset(x, GROUND_Y, L->g1);
        pset(x, GROUND_Y + 1, top);
        pset(x, GROUND_Y + 2, L->g2);
        pset(x, GROUND_Y + 3, ((wx >> 3) & 1) ? L->g2 : RGB(20, 20, 40));
    }
}

void draw_stars(void) {
    int cam = (int)G.camx;
    if (HD) { draw_stars_hd(cam); return; }
    for (int i = 0; i < NSTARS; i++) {
        int layer = G.stars[i].layer;
        uint16_t c = layer == 3 ? RGB(200, 200, 255) : layer == 2 ? RGB(110, 110, 160) : RGB(60, 60, 100);
        pset(star_x(i, cam), G.stars[i].y, c);
    }
}

void draw_particles(void) {
    for (int i = 0; i < MAX_PART; i++) {
        const part_t *p = &G.parts[i];
        if (!p->life) continue;
        if (HD) draw_particle_hd(p);
        else pset((int)(p->x - G.camx), (int)p->y, p->col);
    }
}
