// The world at the display's own resolution: draw.c and render.c hand off to these while
// gfx_hires is set. Each picture is an asset of the sprite sheet (docs/art/assets.json); the
// code here chooses its frame from the game's state.
#include "draw.h"
#include <math.h>

static void art(int asset, int frame, float x, float y, bool flash) {
    canvas_art(&(art_draw_t){.asset = asset, .frame = frame, .x = x, .y = y, .sx = 1, .sy = 1, .show = 1, .flash = flash});
}

// an attached asset (assets.json "attach") on its parent's box at (x, y)
static void attached(int asset, int frame, float x, float y, bool flash) {
    art(asset, frame, x + ART_ASSETS[asset].at_x, y + ART_ASSETS[asset].at_y, flash);
}

static int looping(int frames, int ticks_each) { return (int)(G.frame / (uint32_t)ticks_each) % frames; }

static int bomb_frame(const ent_t *e) {
    float c, s;
    bomb_heading(e->t, &c, &s);
    return (int)(atan2f(s, c) / 1.5707964f * 7 + 0.5f);
}

static int heading_frame(const ent_t *e) {
    return (int)lroundf(atan2f(e->vy, e->vx) / 0.39269908f) & 15;
}

static int treads(const ent_t *e, int frames) { return (int)(fabsf(e->x) / 2) % frames; }

static int fire_frame(const ent_t *e) {
    float life = (float)e->t / FIRE_TICKS;
    int stage = life > 2.0f / 3 ? 0 : life > 1.0f / 3 ? 1 : 2;
    return stage * 4 + looping(4, 2);
}

static int tank_asset(void) { return LV()->missile_tank ? ART_MISSILE_TANK : ART_TANK; }

static void draw_guided_missile(const ent_t *e, float x, float y, bool flash) {
    int h = heading_frame(e);
    if (e->t > 0) art(ART_GUIDED_MISSILE_FLAME, h + 16 * (int)(G.frame & 1), x, y, false);
    art(ART_GUIDED_MISSILE, h, x, y, flash);
}

static void draw_big_icbm(const ent_t *e, float x, float y, bool flash) {
    attached(ART_LAUNCH_PAD, 0, x, y, false);
    art(ART_BIG_ICBM, e->hp < 2, x, y, flash);
}

static void draw_icbm_in_flight(float x, float y, bool flash) {
    attached(ART_ICBM_FLAME, looping(3, 1), x, y, false);
    art(ART_ICBM, 0, x, y, flash);
}

void draw_entity_art(const ent_t *e, float x, float y, bool flash) {
    switch (e->type) {
    case E_TREE:      art(ART_TREE, 0, x, y, flash); break;
    case E_CACTUS:    art(ART_CACTUS, 0, x, y, flash); break;
    case E_HOUSE:     art(ART_HOUSE, 0, x, y, flash); break;
    case E_TOWER:     art(ART_TOWER, 0, x, y, flash); break;
    case E_RADAR:     art(ART_RADAR, looping(4, 10), x, y, flash); break;
    case E_HQ:        art(ART_HQ, 3 - (e->hp < 1 ? 1 : e->hp), x, y, flash); break;
    case E_ICBM:      art(ART_ICBM, 0, x, y, flash); break;
    case E_ICBM_UP:   draw_icbm_in_flight(x, y, flash); break;
    case E_BIGICBM:   draw_big_icbm(e, x, y, flash); break;
    case E_TANK:      art(tank_asset(), treads(e, 3), x, y, flash); break;
    case E_MINITANK:  art(ART_SMALL_TANK, treads(e, 2), x, y, flash); break;
    case E_JET:       art(ART_JET, looping(2, 2), x, y, flash); break;
    case E_BOMBER:    art(ART_BOMBER, looping(2, 2), x, y, flash); break;
    case E_MOTHER:    art(ART_SUPPLY_PLANE, looping(2, 2), x, y, flash); break;
    case E_BALLOON:   art(ART_BALLOON, looping(2, 3), x, y, flash); break;
    case E_CRATE:     art(ART_CRATE_PARACHUTE, 0, x, y, flash); break;
    case E_PACKAGE:   art(ART_FALLING_PACKAGE, 0, x, y, flash); break;
    case E_PBULLET:   art(ART_GUN_ROUND, 0, x, y, flash); break;
    case E_EBULLET:   art(ART_ENEMY_BULLET, 0, x, y, flash); break;
    case E_FLAK:      art(ART_FLAK, looping(2, 2), x, y, flash); break;
    case E_BOMB:      art(ART_BOMB, bomb_frame(e), x, y, flash); break;
    case E_FIRE:      art(ART_GROUND_FIRE, fire_frame(e), x, y, flash); break;
    case E_GMISSILE:  draw_guided_missile(e, x, y, flash); break;
    }
}

void draw_ship_art(float x, float y, int bay) {
    attached(ART_SHIP_EXHAUST, looping(3, 1), x, y, false);
    attached(ART_SHIP_BAY_DOORS, bay_door_steps(bay), x, y, false);
    art(ART_SHIP, 0, x, y, false);
}

void draw_shield_art(float x, float y) {
    attached(ART_SHIELD, (shield_bright() ? 0 : 4) + looping(4, 1), x, y, false);
}

void draw_ground_art(const level_t *L) {
    int asset = ART_GROUND_M1 + (int)(L - LEVELS);
    float tile = ART_ASSETS[asset].box_w;
    for (float x = -fmodf(G.camx, tile); x < SCR_W; x += tile) art(asset, 0, x, GROUND_Y, false);
}

static int star_twinkle(int i) {
    uint32_t phase = (G.frame / 4 + (uint32_t)i * 7u) % 23u;
    return phase < 2 ? (int)phase + 1 : 0;
}

void draw_stars_art(void) {
    static const int ASSET[] = {0, ART_STAR_FAR, ART_STAR_MID, ART_STAR_NEAR};
    for (int i = 0; i < NSTARS; i++) {
        const star_t *s = &G.stars[i];
        float x = fmodf(s->x - G.camx / (float)(4 - s->layer), SCR_W);
        if (x < 0) x += SCR_W;
        art(ASSET[s->layer], s->layer == 3 ? star_twinkle(i) : 0, x, s->y, false);
    }
}

static bool smoky(uint16_t c) { return c == C_SMOKE || c == RGB(110, 110, 120) || c == RGB(160, 160, 160); }

void draw_particles_art(void) {
    for (int i = 0; i < MAX_PART; i++) {
        const part_t *p = &G.parts[i];
        if (!p->life) continue;
        int asset = smoky(p->col) ? ART_PARTICLE_SMOKE : (i & 1) ? ART_PARTICLE_CHUNK : ART_PARTICLE_SPARK;
        int frame = p->life > 18 ? 0 : p->life > 12 ? 1 : p->life > 6 ? 2 : 3;
        canvas_art(&(art_draw_t){.asset = asset, .frame = frame, .x = p->x - G.camx, .y = p->y, .sx = 1, .sy = 1, .show = 1, .tint = p->col});
    }
}

void draw_blasts_art(void) {
    for (int i = 0; i < MAX_BLAST; i++) {
        const blast_t *b = &G.blasts[i];
        if (!b->ticks) continue;
        int asset = b->big ? ART_EXPLOSION_LARGE : ART_EXPLOSION_SMALL;
        const art_asset_t *a = &ART_ASSETS[asset];
        int frame = (blast_ticks(b->big) - b->ticks) / BLAST_TICKS_PER_FRAME;
        art(asset, frame, b->x - G.camx - a->box_w / 2, b->y - a->box_h / 2, false);
    }
}

void draw_bomb_line_art(void) { art(ART_BOMB_LINE_MARKER, 0, 0, BOMB_LINE, false); }

void draw_hud_rule_art(void) { canvas_rect(0, HUD_H - 1.25f, SCR_W, 0.25f, RGB(30, 30, 70)); }

void draw_fuel_gauge_art(float x, float y) {
    art(ART_FUEL_GAUGE, 0, x, y, false);
    if (!fuel_bar_shown()) return;
    const art_asset_t *fill = &ART_ASSETS[ART_FUEL_FILL];
    canvas_art(&(art_draw_t){.asset = ART_FUEL_FILL, .x = x + fill->at_x, .y = y + fill->at_y, .sx = 1, .sy = 1,
                             .show = (float)fuel_bar_w() / 50, .tint = fuel_colour()});
}

void draw_spare_ship_art(float x, float y) { art(ART_SPARE_SHIP_ICON, 0, x, y, false); }

// sx < 0: seen from behind, mirrored
void draw_logo_art(float cx, float top, float sx, float sy) {
    const art_asset_t *face = &ART_ASSETS[ART_LOGO_FACE], *shadow = &ART_ASSETS[ART_LOGO_SHADOW];
    float w = fabsf(sx) / 3, h = sy / 3, x = cx - face->box_w * w / 2;
    bool back = sx < 0;
    canvas_art(&(art_draw_t){.asset = ART_LOGO_SHADOW, .x = x + shadow->at_x * w, .y = top + shadow->at_y * h,
                             .sx = w, .sy = h, .show = 1, .flip = back});
    canvas_art(&(art_draw_t){.asset = ART_LOGO_FACE, .x = x, .y = top, .sx = w, .sy = h, .show = 1, .flip = back,
                             .tint = back ? RGB(200, 160, 120) : 0});
}

static void icon(int asset, float x, float y, float height) {
    float s = height > 0 ? height / ART_ASSETS[asset].box_h : 1;
    canvas_art(&(art_draw_t){.asset = asset, .x = x, .y = y, .sx = s, .sy = s, .show = 1});
}

// placed as render.c places the 240x135 icons
void draw_points_icon_art(int x, int y, int type) {
    switch (type) {
    case E_HOUSE:    icon(ART_HOUSE, x, y, 0); break;
    case E_TOWER:    icon(ART_TOWER, x + 3, y - 3, 12); break;
    case E_ICBM:     icon(ART_ICBM, x + 3, y - 3, 12); break;
    case E_MINITANK: icon(ART_SMALL_TANK, x + 1, y + 2, 0); break;
    case E_JET:      icon(ART_JET, x, y + 2, 0); break;
    case E_BOMBER:   icon(ART_BOMBER, x - 4, y + 2, 0); break;
    case E_BALLOON:  icon(ART_BALLOON, x + 5, y - 2, 0); break;
    case E_CRATE:    icon(ART_CRATE_PARACHUTE, x + 2, y - 3, 0); break;
    case E_RADAR:    icon(ART_RADAR, x + 1, y - 3, 0); break;
    }
}
