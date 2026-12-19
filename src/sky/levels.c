#include "sky.h"
#include "sprites.h"

static const scenery_t TOWN[] = {{35, E_TREE}, {75, E_HOUSE}, {100, E_TOWER}};
static const scenery_t TOWN_ICBM[] = {{25, E_TREE}, {50, E_HOUSE}, {65, E_TOWER}, {100, E_ICBM}};
static const scenery_t DESERT[] = {{70, E_CACTUS}, {100, E_NONE}};
static const scenery_t CITY[] = {{25, E_HOUSE}, {45, E_TOWER}, {70, E_ICBM}, {100, E_MINITANK}};

const level_t LEVELS[NLEVELS] = {
    {"BOMB THE RADAR",   RGB(60, 200, 60),   RGB(20, 110, 40),  TOWN,      .target = E_RADAR,   .target_dist = 1450},
    {"DESTROY THE TANK", RGB(170, 110, 50),  RGB(100, 60, 25),  DESERT,    .jets = true, .target = E_TANK, .tank_speed = 2.85f},
    {"BOMB THE MISSILE", RGB(120, 120, 255), RGB(50, 50, 150),  TOWN_ICBM, .bombers = true, .icbms = true,
     .target = E_BIGICBM, .target_dist = 1700},
    {"STOP THE TANK",    RGB(230, 200, 120), RGB(170, 130, 60), DESERT,    .jets = true, .jets_shoot = true,
     .target = E_TANK, .tank_speed = 3.0f, .missile_tank = true, .tank_dodges = true},
    {"BOMB THE HQ",      RGB(220, 80, 80),   RGB(120, 40, 40),  CITY,      .jets = true, .jets_shoot = true, .bombers = true,
     .icbms = true, .target = E_HQ, .target_dist = 2100},
};

static void spawn_scenery(float wx) {
    int r = rndi(0, 99);
    const scenery_t *s = LV()->scenery;
    while (r >= s->upto) s++;
    if (s->type != E_NONE) spawn_on_ground(s->type, wx);
}

static void spawn_target(float wx) {
    ent_t *e = spawn_on_ground(LV()->target, wx);
    if (e) { e->target = true; G.target_up = true; }
}

const sprite_t *tank_sprite(void) { return LV()->missile_tank ? &SPR_MTANK : &SPR_TANK; }

static void spawn_tank(float wx) {
    const sprite_t *sp = tank_sprite();
    ent_t *e = spawn(E_TANK, true, wx, GROUND_Y - sp->h, spr_w(sp), sp->h);
    if (e) { e->target = true; e->hp = 1; e->vx = G.speed; e->t = GM_RELOAD * 2; G.target_up = true; }
}

void scroll_scenery(bool targets) {
    while (G.next_ground < G.camx + SCR_W + 20) {
        if (targets && !G.target_up && LV()->target != E_TANK && G.camx >= G.target_due) {
            spawn_target(G.next_ground + 10);
            G.next_ground += TARGET_GAP;
        } else {
            spawn_scenery(G.next_ground);
            G.next_ground += (float)rndi(SCENERY_GAP_MIN, SCENERY_GAP_MAX);
        }
    }
}

static void spawn_supply_plane(void) {
    ent_t *e = spawn_kind(E_MOTHER, false, SCR_W + 4, HUD_H + 2);
    if (e) { e->vx = -1.4f * AIR_X2; e->t = (int16_t)rndi(60, 170); sky_sfx(SFX_MOTHER); }  // t: screen x of the drop
    G.t_mother = rndi(600, 840);
}

static int jets_in_formation(void) { return (LV()->jets_shoot && (rnd() & 1)) ? 3 : 1; }

static void spawn_jets(void) {
    int n = jets_in_formation();
    float y = rndf(HUD_H + 6, 84);
    for (int k = 0; k < n; k++) {
        ent_t *e = spawn_kind(E_JET, false, SCR_W + 4 + k * 22, y + k * 9 - (n > 1 ? 9 : 0));
        if (e) { e->vx = -3.2f * AIR_X2 * (0.9f + 0.1f * diff()); e->t = (int16_t)rndi(10, 50); }
    }
    sky_sfx(SFX_JET);
    G.t_jet = (int)(rndi(70, 150) / diff());
}

static void spawn_bomber(void) {
    ent_t *e = spawn_kind(E_BOMBER, false, SCR_W + 4, rndf(HUD_H + 8, 46));
    if (e) { e->vx = -0.9f * AIR_X2; e->t = (int16_t)rndi(20, 50); }
    G.t_bomber = (int)(rndi(150, 260) / diff());
}

void spawn_mission(void) {
    const level_t *L = LV();
    if (L->target == E_TANK && !G.target_up && G.state == GS_PLAY) spawn_tank(G.camx + SCR_W + 8);
    if (--G.t_mother <= 0) spawn_supply_plane();
    if (L->jets && --G.t_jet <= 0) spawn_jets();
    if (L->bombers && --G.t_bomber <= 0) spawn_bomber();
}

void start_level(int lvl) {
    G.level = lvl;
    clear_world();
    G.camx = 0; G.speed = SPEED_SLOW;
    ship_place(40); G.pvy = 0; G.bay = 0; G.alive = true; G.respawn = 0; G.invuln = 0; G.shield = 0; G.cooldown = 0;
    ship_refit();
    G.t_mother = rndi(240, 420); G.t_jet = FIRST_JET; G.t_bomber = 120;
    G.next_ground = SCENERY_FIRST;
    G.target_up = false;
    G.target_due = (float)LV()->target_dist;
    G.state = GS_INTRO; G.timer = G.demo ? INTRO_TICKS_DEMO : INTRO_TICKS;
    G.demo_t = 0;
    if (!G.demo) sky_sfx(SFX_START);
}

void new_game(int lvl) {
    G.score = 0; G.lives = LIVES_START; G.loop = 0;
    start_level(lvl);
}

void target_destroyed(ent_t *e) {
    G.target_up = false;
    explode(ent_sx(e) + e->w / 2.0f, e->y, C_WHITE, RGB(255, 60, 30), 60, 3.0f);
    add_score(TARGET_PTS * (G.level + 1));
    sky_sfx(SFX_CLEAR);
    G.state = GS_CLEAR; G.timer = CLEAR_TICKS;
    G.pvx = 0; G.pvy = 0; G.shield = 0;
}
