// SKY STRIKE game logic and renderer: an arcade plugin (see the end of the file).
#include "game.h"
#include "gfx.h"
#include "music.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "sprites_hd.h"

// ---------------------------------------------------------------- tuning
#define HUD_H        10
#define GROUND_Y     122          // first ground row
#define SHIP_W       18
#define SHIP_H       7
#define SHIP_MIN_Y   19           // just below the tanker plane's altitude: you cannot fly as high as it
#define SHIP_MAX_Y   92           // ship bottom = 99, 23 px above ground
#define TOWER_H      34
#define BOMB_LINE    (GROUND_Y - TOWER_H - SHIP_H + 2)  // ship y >= this: bay opens; hull now low enough to clip a tower top
#define TANK_LEAD    90           // tank tries to sit this far ahead of the ship
#define TANK_ACCEL   0.07f        // per tick: the tank's lag
#define TANK_REV     2.0f         // top reverse speed
#define BAY_TICKS    10           // bay door travel time; bombs can still drop while the doors close
// Throttle, after Star Blazer: right opens it, left closes it, let go and it slowly
// eases back to cruise. The faster you go, the faster the ground runs and the
// further right the ship sits on the screen.
#define SPEED_SLOW   2.0f         // ground scroll at cruise (px per tick)
#define SPEED_FAST   3.2f         // ground scroll at full throttle
#define THR_UP       (1.0f / 45)  // per tick holding right: cruise to full in 1.5 s
#define THR_DOWN     (1.0f / 30)  // per tick holding left: full to cruise in 1 s
#define THR_COAST    (1.0f / 240) // per tick with neither: back to cruise in 8 s
#define SHIP_X_SLOW  20.0f        // where the ship sits at cruise ...
#define SHIP_X_FAST  165.0f       // ... and at full throttle
#define AIR_X2       2.0f         // all aircraft move this much faster than the original tuning
#define SHIP_X       (AIR_X2 * 0.9f)  // the player's ship: 10% slower than the rest
#define GM_FUEL      55           // guided missile: ticks of thrust, then it falls
#define GM_RELOAD    GAME_FPS     // the missile tank reloads in 1 s
#define GM_SPEED     3.1f
#define GM_TURN      0.085f       // how hard it can steer per tick (radians, roughly)
#define FIRE_TICKS   36           // a ground explosion burns this long
#define FIRE_W       14
#define FIRE_H       10
#define FUEL_MAX     3000
#define FUEL_BURN    1            // per tick
#define FUEL_SHOT    4            // per gun round
#define SHIELD_COST  (FUEL_MAX / 10)
#define SHIELD_TICKS GAME_FPS     // 1 s
#define BOMBS_MAX    30
#define LIVES_START  3


// ---------------------------------------------------------------- sound
// the attract-mode demo plays silently
static bool quiet;
static void sky_sfx(int id) { if (!quiet) (sfx)(id); }
#define sfx(id) sky_sfx(id)

// ---------------------------------------------------------------- palette / sprites
static const char *const S_SHIP[] = {
    "...SS.............",
    "...WWS............",
    "..sWWWWWWWWWC.....",
    "OYWWWWWWWWWWWWWCC.",
    "..sWWWWWWWWWWS....",
    "....SSWW..........",
    "......S...........",
};
static const char *const S_MOTHER[] = {
    "........PPPPPPPP........",
    "....PPPPMMMMMMMMPPPP....",
    "..PPMMCCMMCCMMCCMMCCPP..",
    "PPPPPPPPPPPPPPPPPPPPPPPP",
    "..bbbb............bbbb..",
};
static const char *const S_CRATE[] = {
    "...WWWWW...",
    ".WWWRWRWWW.",
    "WWWWWWWWWWW",
    "S.........S",
    ".S.......S.",
    "..S.....S..",
    "...S...S...",
    "....S.S....",
    "...NNNNN...",
    "...NYNYN...",
    "...NNNNN...",
};
static const char *const S_JET[] = {
    "...........RR.",
    "......SSSSSRR.",
    "CSSSSSSSSSSSSR",
    ".DSSSSSSSSSS..",
    ".........DD...",
};
static const char *const S_BOMBER[] = {
    "..................bb..",
    "....CCCCCCCCCCCCCbbb..",
    "CcBBBBBBBBBBBBBBBBBBBB",
    ".BBBBBBBBBBBBBBBBBBBB.",
    ".....DD.......DD......",
};
static const char *const S_BALLOON[] = {
    "...RRR...",
    ".RRYYYRR.",
    "RRYYRYYRR",
    "RYYRRRYYR",
    "RRYYRYYRR",
    ".RRYYYRR.",
    "..RRYRR..",
    "...RYR...",
    "...S.S...",
    "...S.S...",
    "...NNN...",
    "...NNN...",
};
static const char *const S_TANK[] = {
    "..........gggggg..........",
    ".........gGGGGGGgSSSSSSSSS",
    "........gggggggggg........",
    "....gggggggggggggggggg....",
    "..gGGGGGGGGGGGGGGGGGGGGg..",
    ".gggggggggggggggggggggggg.",
    "DDDDDDDDDDDDDDDDDDDDDDDDDD",
    "DsDDsDDsDDsDDsDDsDDsDDsDDD",
    "DDsDDsDDsDDsDDsDDsDDsDDsDD",
    ".DDDDDDDDDDDDDDDDDDDDDDDD.",
};
// mission 4: a missile tank, launcher rail raised
static const char *const S_MTANK[] = {
    "...................RR.....",
    ".................SSRW.....",
    "...............SSSS.......",
    ".............SSSS.........",
    "..........ggSSgg..........",
    "........gggggggggg........",
    "....gggggggggggggggggg....",
    "..gGGGGGGGGGGGGGGGGGGGGg..",
    ".gggggggggggggggggggggggg.",
    "DDDDDDDDDDDDDDDDDDDDDDDDDD",
    "DsDDsDDsDDsDDsDDsDDsDDsDDD",
    "DDsDDsDDsDDsDDsDDsDDsDDsDD",
    ".DDDDDDDDDDDDDDDDDDDDDDDD.",
};
static const char *const S_MINITANK[] = {
    "....NNNN......",
    "SSSSNNNNNN....",
    "..NNNNNNNNNN..",
    ".NNNNNNNNNNNN.",
    "DDDDDDDDDDDDDD",
    "DsDDsDDsDDsDDD",
    ".DDDDDDDDDDDD.",
};
static const char *const S_TREE[] = {
    "....ggg....",
    "..ggGGGgg..",
    ".gGGGgGGGg.",
    "gGGgGGGGGGg",
    "gGGGGGGgGGg",
    ".gGGGGGGGg.",
    "gGGgGGGGGGg",
    ".gGGGGGgGg.",
    "..ggGGGgg..",
    "....gNg....",
    ".....N.....",
    ".....N.....",
    "....NNN....",
};
static const char *const S_HOUSE[] = {
    "......R......",
    "....RRRRR....",
    "..RRRRRRRRR..",
    "RRRRRRRRRRRRR",
    ".TTTTTTTTTTT.",
    ".TCCTTTTTCCT.",
    ".TCCTTNNTCCT.",
    ".TTTTTNNTTTT.",
};
static const char *const S_CACTUS[] = {
    "...g...",
    "..gGg..",
    "..gGg.g",
    "g.gGg.G",
    "G.gGgGG",
    "GGgGg..",
    "..gGg..",
    "..gGg..",
    "..gGg..",
};
static const char *const S_RADAR1[] = {
    "SS...........",
    ".sSS.........",
    "..sSSS....R..",
    "...sSSSS.R...",
    "....sSSSSS...",
    ".....sSSSSS..",
    "......sSSSSS.",
    "........SS...",
    ".......SSSS..",
    "......SSSSSS.",
    "....DDDDDDDD.",
};
static const char *const S_RADAR2[] = {
    "...........SS",
    ".........SSs.",
    "..R....SSSs..",
    "...R.SSSSs...",
    "...SSSSSs....",
    "..SSSSSs.....",
    ".SSSSSs......",
    "...SS........",
    "..SSSS.......",
    ".SSSSSS......",
    ".DDDDDDDD....",
};
static const char *const S_HQ[] = {
    "..............RR..............",
    "..............RRRR............",
    "..............S...............",
    "........SSSSSSSSSSSSSS........",
    "......SSSssssssssssssSSS......",
    "....SSSssYssYssYssYssssSSS....",
    "..SSSSSSSSSSSSSSSSSSSSSSSSSS..",
    "..SsYsYsYsYsYsYsYsYsYsYsYsSS..",
    "..SssssssssssssssssssssssssS..",
    "..SsYsYsYsYsDDDDDsYsYsYsYsSS..",
    "..SssssssssssDDDDDssssssssSS..",
    "DDDDDDDDDDDDDDDDDDDDDDDDDDDDDD",
};

static const sprite_t SPR_SHIP = SPR2(S_SHIP, S_SHIP_HD), SPR_MOTHER = SPR2(S_MOTHER, S_MOTHER_HD), SPR_CRATE = SPR2(S_CRATE, S_CRATE_HD),
    SPR_JET = SPR2(S_JET, S_JET_HD), SPR_BOMBER = SPR2(S_BOMBER, S_BOMBER_HD), SPR_BALLOON = SPR2(S_BALLOON, S_BALLOON_HD),
    SPR_TANK = SPR2(S_TANK, S_TANK_HD), SPR_MTANK = SPR2(S_MTANK, S_MTANK_HD),
    SPR_MINITANK = SPR2(S_MINITANK, S_MINITANK_HD), SPR_TREE = SPR2(S_TREE, S_TREE_HD), SPR_HOUSE = SPR2(S_HOUSE, S_HOUSE_HD),
    SPR_CACTUS = SPR2(S_CACTUS, S_CACTUS_HD), SPR_RADAR1 = SPR2(S_RADAR1, S_RADAR1_HD), SPR_RADAR2 = SPR2(S_RADAR2, S_RADAR2_HD),
    SPR_HQ = SPR2(S_HQ, S_HQ_HD);

// ---------------------------------------------------------------- entities
enum {
    E_NONE, E_TREE, E_HOUSE, E_TOWER, E_CACTUS, E_RADAR, E_ICBM, E_BIGICBM, E_HQ, E_TANK, E_MINITANK,
    E_JET, E_BOMBER, E_BALLOON, E_MOTHER, E_CRATE, E_PBULLET, E_BOMB, E_FLAK, E_EBULLET, E_FIRE, E_GMISSILE,
};
typedef struct {
    uint8_t type;
    bool world;     // x in world coords (scrolls) vs screen coords
    bool target;    // destroying it completes the mission
    float x, y, vx, vy;
    int16_t w, h, hp, t, state, flash;
    uint8_t burnt;  // id of the last ground fire that hit it (one hit per fire)
    uint8_t aux;    // bomber: times it has come back round in front of you
} ent_t;

#define MAX_ENT 110
static ent_t ents[MAX_ENT];

typedef struct { float x, y, vx, vy; uint8_t life; uint16_t col; } part_t;
#define MAX_PART 140
static part_t parts[MAX_PART];

typedef struct { int16_t x, y; uint8_t layer; } star_t;
#define NSTARS 36
static star_t stars[NSTARS];

static ent_t *spawn(int type, bool world, float x, float y, int w, int h) {
    for (int i = 0; i < MAX_ENT; i++) {
        if (ents[i].type == E_NONE) {
            ent_t *e = &ents[i];
            memset(e, 0, sizeof *e);
            e->type = (uint8_t)type; e->world = world; e->x = x; e->y = y; e->w = (int16_t)w; e->h = (int16_t)h; e->hp = 1;
            return e;
        }
    }
    return NULL;
}

// ---------------------------------------------------------------- levels
enum { GS_TITLE, GS_INTRO, GS_PLAY, GS_CLEAR, GS_OVER, GS_WIN, GS_LOGO, GS_SCORES, GS_POINTS };

// attract mode timing (ticks at 30/s)
#define TITLE_IDLE   300          // title screen this long untouched starts the demo
#define DEMO_TICKS   450          // each demo mission plays 15 s (or until the ship is lost)
#define LOGO_SPIN    70           // logo spins into place ...
#define LOGO_TICKS   240          // ... then the credits show under it
#define SCORES_TICKS 180
#define POINTS_TICKS 240

// high score table (kept in RAM while the arcade is powered)
#define NHS 5
typedef struct { uint32_t score; uint8_t level, loop; } hs_t;
static hs_t hs[NHS] = { {20000, 4, 0}, {15000, 3, 0}, {10000, 2, 0}, {5000, 1, 0}, {2500, 0, 0} };

static const char *const CREDITS[] = {
    "DESIGNED BY JOE JULICHER",
    "PROGRAMMED WITH CLAUDE",
    "PICO ARCADE  2026",
};
enum { SET_NONE, SET_TOWN, SET_TOWN_ICBM, SET_DESERT, SET_CITY };

typedef struct {
    const char *goal;
    uint16_t g1, g2;          // ground stripe colours
    uint8_t set;              // scenery generator
    bool jets, jets_shoot, bombers, icbms, minitanks;
    uint8_t target;           // entity type that ends the mission
    int target_dist;          // world px before the target shows up (static targets)
    float tank_speed;
} level_t;

static const level_t LEVELS[5] = {
    {"BOMB THE RADAR",    RGB(60, 200, 60),  RGB(20, 110, 40),  SET_TOWN,      false, false, false, false, false, E_RADAR,   1450, 0},
    {"DESTROY THE TANK",  RGB(170, 110, 50), RGB(100, 60, 25),  SET_DESERT,     true,  false, false, false, false, E_TANK,    0,    2.85f},
    {"BOMB THE MISSILE",  RGB(120, 120, 255),RGB(50, 50, 150),  SET_TOWN_ICBM, false, false, true,  true,  false, E_BIGICBM, 1700, 0},
    {"STOP THE TANK",     RGB(230, 200, 120),RGB(170, 130, 60), SET_DESERT,    true,  true,  false, false, false, E_TANK,    0,    3.0f},
    {"BOMB THE HQ",       RGB(220, 80, 80),  RGB(120, 40, 40),  SET_CITY,      true,  true,  true,  true,  true,  E_HQ,      2100, 0},
};

// ---------------------------------------------------------------- state
static struct {
    int state, timer, level, loop;
    uint32_t score, hiscore;
    int lives, fuel, bombs;
    float camx, speed, thr;       // thr: throttle 0 (cruise) .. 1 (full)
    // player
    float px, py, pvy, pvx;
    int bay;                      // 0 = closed .. BAY_TICKS = fully open
    bool alive;
    int respawn, invuln, shield, cooldown;
    // spawn timers
    int t_mother, t_jet, t_bomber, t_flak;
    float next_ground;
    bool target_up;           // target entity currently exists
    float target_due;         // camx at which to (re)spawn a static target
    int title_sel;
    bool demo;                    // attract-mode autopilot is flying
    int demo_t, idle;
    bool prev_a, prev_b, prev_start, prev_up, prev_down;
    uint32_t frame;
} G;

static const level_t *LV(void) { return &LEVELS[G.level]; }
static float diff(void) { return 1.0f + 0.25f * (float)G.loop; }

static float ent_sx(const ent_t *e) { return e->world ? e->x - G.camx : e->x; }

static bool overlap(float ax, float ay, int aw, int ah, float bx, float by, int bw, int bh) {
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

static uint8_t fire_id;

// A bomb going off on the ground: a burning blast that keeps sliding along the
// ground with the bomb's momentum and wipes out whatever it touches.
static void ground_fire(float wx_center, float vx) {
    ent_t *f = NULL;
    for (int i = 0; i < MAX_ENT && !f; i++) if (ents[i].type == E_NONE) f = &ents[i];
    if (!f) return;
    memset(f, 0, sizeof *f);
    f->type = E_FIRE; f->world = true; f->hp = 1;
    f->x = wx_center - FIRE_W / 2.0f; f->y = GROUND_Y - FIRE_H; f->w = FIRE_W; f->h = FIRE_H;
    f->vx = vx; f->t = FIRE_TICKS;
    if (++fire_id == 0) fire_id = 1;
    f->state = fire_id;
    sfx(SFX_BOOM);
}

static void explode(float sx, float y, uint16_t c1, uint16_t c2, int n, float force) {
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < MAX_PART; i++) {
            if (parts[i].life == 0) {
                part_t *p = &parts[i];
                p->x = sx + G.camx; p->y = y;
                p->vx = rndf(-force, force); p->vy = rndf(-force * 1.2f, force * 0.6f);
                p->life = (uint8_t)rndi(10, 26);
                p->col = (rnd() & 1) ? c1 : c2;
                break;
            }
        }
    }
}
static void boom(const ent_t *e) {
    sfx(SFX_BOOM);
    explode(ent_sx(e) + e->w / 2.0f, e->y + e->h / 2.0f, RGB(255, 140, 0), RGB(255, 230, 40), 14 + e->w / 2, 1.8f);
}

// ---------------------------------------------------------------- level setup
static void clear_world(void) {
    memset(ents, 0, sizeof ents);
    memset(parts, 0, sizeof parts);
}

static void spawn_tank(float wx) {
    const sprite_t *sp = G.level == 3 ? &SPR_MTANK : &SPR_TANK;
    ent_t *e = spawn(E_TANK, true, wx, GROUND_Y - sp->h, spr_w(sp), sp->h);
    if (e) { e->target = true; e->hp = 1; e->vx = G.speed; e->t = GM_RELOAD * 2; G.target_up = true; }
}

#define L0_JET_DELAY 8   // jets are on you as soon as the mission starts
static void start_level(int lvl) {
    G.level = lvl;
    clear_world();
    G.camx = 0; G.speed = SPEED_SLOW; G.thr = 0;
    G.px = SHIP_X_SLOW; G.thr = 0; G.py = 40; G.pvy = 0; G.bay = 0; G.alive = true; G.respawn = 0; G.invuln = 0; G.shield = 0; G.cooldown = 0;
    G.fuel = FUEL_MAX; G.bombs = BOMBS_MAX;
    G.t_mother = rndi(240, 420); G.t_jet = L0_JET_DELAY; G.t_bomber = 120; G.t_flak = 60;
    G.next_ground = 200;
    G.target_up = false;
    G.target_due = (float)LV()->target_dist;
    G.state = GS_INTRO; G.timer = G.demo ? 40 : 75;
    G.demo_t = 0;
    if (!G.demo) sfx(SFX_START);
}

static void new_game(int lvl) {
    G.score = 0; G.lives = LIVES_START; G.loop = 0;
    start_level(lvl);
}

// ---------------------------------------------------------------- spawning
static void spawn_ground(float wx) {
    int set = LV()->set;
    int r = rndi(0, 99);
    ent_t *e = NULL;
    switch (set) {
    case SET_TOWN:
        if (r < 35)      e = spawn(E_TREE, true, wx, GROUND_Y - SPR_TREE.h, spr_w(&SPR_TREE), SPR_TREE.h);
        else if (r < 75) e = spawn(E_HOUSE, true, wx, GROUND_Y - SPR_HOUSE.h, spr_w(&SPR_HOUSE), SPR_HOUSE.h);
        else             e = spawn(E_TOWER, true, wx, GROUND_Y - TOWER_H, 7, TOWER_H);
        break;
    case SET_TOWN_ICBM:
        if (r < 25)      e = spawn(E_TREE, true, wx, GROUND_Y - SPR_TREE.h, spr_w(&SPR_TREE), SPR_TREE.h);
        else if (r < 50) e = spawn(E_HOUSE, true, wx, GROUND_Y - SPR_HOUSE.h, spr_w(&SPR_HOUSE), SPR_HOUSE.h);
        else if (r < 65) e = spawn(E_TOWER, true, wx, GROUND_Y - TOWER_H, 7, TOWER_H);
        else             e = spawn(E_ICBM, true, wx, GROUND_Y - 24, 7, 24);
        break;
    case SET_DESERT:
        if (r < 70)      e = spawn(E_CACTUS, true, wx, GROUND_Y - SPR_CACTUS.h, spr_w(&SPR_CACTUS), SPR_CACTUS.h);
        break;
    case SET_CITY:
        if (r < 25)      e = spawn(E_HOUSE, true, wx, GROUND_Y - SPR_HOUSE.h, spr_w(&SPR_HOUSE), SPR_HOUSE.h);
        else if (r < 45) e = spawn(E_TOWER, true, wx, GROUND_Y - TOWER_H, 7, TOWER_H);
        else if (r < 70) e = spawn(E_ICBM, true, wx, GROUND_Y - 24, 7, 24);
        else {
            e = spawn(E_MINITANK, true, wx, GROUND_Y - SPR_MINITANK.h, spr_w(&SPR_MINITANK), SPR_MINITANK.h);
            if (e) { e->vx = -0.4f; e->t = rndi(30, 90); }
        }
        break;
    default: break;
    }
    (void)e;
}

static void spawn_target(float wx) {
    const level_t *L = LV();
    ent_t *e = NULL;
    switch (L->target) {
    case E_RADAR:   e = spawn(E_RADAR, true, wx, GROUND_Y - SPR_RADAR1.h, spr_w(&SPR_RADAR1), SPR_RADAR1.h); break;
    case E_BIGICBM: e = spawn(E_BIGICBM, true, wx, GROUND_Y - 36, 11, 36); if (e) e->hp = 2; break;
    case E_HQ:      e = spawn(E_HQ, true, wx, GROUND_Y - SPR_HQ.h, spr_w(&SPR_HQ), SPR_HQ.h); if (e) e->hp = 3; break;
    default: break;
    }
    if (e) { e->target = true; G.target_up = true; }
}

static void spawn_air(void) {
    const level_t *L = LV();
    // mothership with supply crate
    if (--G.t_mother <= 0) {
        ent_t *e = spawn(E_MOTHER, false, SCR_W + 4, HUD_H + 2, spr_w(&SPR_MOTHER), SPR_MOTHER.h);
        if (e) { e->vx = -1.4f * AIR_X2; e->t = rndi(60, 170); sfx(SFX_MOTHER); }  // t = screen x where crate drops
        G.t_mother = rndi(600, 840);
    }
    if (L->jets && --G.t_jet <= 0) {
        int n = (L->jets_shoot && (rnd() & 1)) ? 3 : 1;
        float y = rndf(HUD_H + 6, 84);
        for (int k = 0; k < n; k++) {
            ent_t *e = spawn(E_JET, false, SCR_W + 4 + k * 22, y + k * 9 - (n > 1 ? 9 : 0), spr_w(&SPR_JET), SPR_JET.h);
            if (e) { e->vx = -3.2f * AIR_X2 * (0.9f + 0.1f * diff()); e->t = rndi(10, 50); }
        }
        sfx(SFX_JET);
        G.t_jet = (int)(rndi(70, 150) / diff());
    }
    if (L->bombers && --G.t_bomber <= 0) {
        ent_t *e = spawn(E_BOMBER, false, SCR_W + 4, rndf(HUD_H + 8, 46), spr_w(&SPR_BOMBER), SPR_BOMBER.h);
        if (e) { e->vx = -0.9f * AIR_X2; e->hp = 2; e->t = rndi(20, 50); }
        G.t_bomber = (int)(rndi(150, 260) / diff());
    }
}

// ---------------------------------------------------------------- player
static void kill_player(void) {
    if (!G.alive) return;
    G.alive = false;
    sfx(SFX_DIE);
    explode(G.px + SHIP_W / 2, G.py + 3, RGB(255, 255, 255), RGB(255, 140, 0), 40, 2.4f);
    G.lives--;
    G.respawn = 70;
}

static void add_score(int pts) {
    G.score += (uint32_t)pts;
    if (!G.demo && G.score > G.hiscore) G.hiscore = G.score;   // the demo's score is for show
}

static void target_destroyed(ent_t *e) {
    G.target_up = false;
    explode(ent_sx(e) + e->w / 2.0f, e->y, RGB(255, 255, 255), RGB(255, 60, 30), 60, 3.0f);
    add_score(1000 * (G.level + 1));
    sfx(SFX_CLEAR);
    G.state = GS_CLEAR; G.timer = 120;
    G.pvx = 0; G.pvy = 0; G.shield = 0;   // victory run: untouchable, zooms up and away
}

// returns true if entity destroyed
static bool damage(ent_t *e, int pts) {
    e->flash = 4;
    if (--e->hp > 0) return false;
    if (e->target) { target_destroyed(e); e->type = E_NONE; return true; }
    boom(e);
    add_score(pts);
    e->type = E_NONE;
    return true;
}

static void player_input(const input_t *in) {
    bool want_open = G.alive && G.py >= BOMB_LINE;
    if (want_open && G.bay < BAY_TICKS) G.bay++;
    if (!want_open && G.bay > 0) G.bay--;
    bool bay_open = G.bay > 0;            // doors not yet shut: A still drops bombs
    float frac = (float)G.bay / BAY_TICKS;
    (void)frac;
    if (!G.alive) { G.speed += (SPEED_SLOW - G.speed) * 0.1f; return; }
    if (G.fuel > 0) {
        if (in->right) G.thr += THR_UP;
        else if (in->left) G.thr -= THR_DOWN;
        else G.thr -= THR_COAST;
    } else G.thr -= THR_COAST;
    if (G.thr < 0) G.thr = 0;
    if (G.thr > 1) G.thr = 1;
    G.speed = SPEED_SLOW + (SPEED_FAST - SPEED_SLOW) * G.thr;

    float old_px = G.px, old_py = G.py;
    if (G.fuel > 0) {
        if (in->up) G.py -= 1.6f * SHIP_X;
        if (in->down) G.py += 1.6f * SHIP_X;
        if (G.py < SHIP_MIN_Y) G.py = SHIP_MIN_Y;
        if (G.py > SHIP_MAX_Y) G.py = SHIP_MAX_Y;
        G.fuel -= FUEL_BURN;
        if (G.fuel < 0) G.fuel = 0;
        G.pvy = G.py - old_py;
    } else {
        // engine out: glide down into the ground
        G.pvy += 0.04f;
        G.py += G.pvy;
        if (G.py + SHIP_H >= GROUND_Y) kill_player();
    }
    // the ship's place on the screen shows its speed (eased in and out)
    float ez = G.thr * G.thr * (3 - 2 * G.thr);
    G.px = SHIP_X_SLOW + (SHIP_X_FAST - SHIP_X_SLOW) * ez;
    G.pvx = G.px - old_px;

    if (G.cooldown > 0) G.cooldown--;
    if (in->a && G.cooldown == 0 && G.fuel > 0) {
        if (bay_open) {
            if (G.bombs > 0) {
                ent_t *b = spawn(E_BOMB, true, G.camx + G.px + 7, G.py + SHIP_H, 4, 4);
                if (b) { b->vx = G.speed + G.pvx; b->vy = 0.4f + G.pvy; G.bombs--; sfx(SFX_BOMB); }  // inherits ship motion: climb + release = toss
                G.cooldown = 10;
            }
        } else {
            ent_t *b = spawn(E_PBULLET, false, G.px + SHIP_W, G.py + 3, 6, 1);
            if (b) { b->vx = 7.0f; b->t = 32; G.fuel -= FUEL_SHOT; sfx(SFX_GUN); }
            G.cooldown = 6;
        }
    }
    if (in->b && !G.prev_b && G.shield == 0 && G.fuel >= SHIELD_COST) {
        G.shield = SHIELD_TICKS;
        sfx(SFX_SHIELD);
        G.fuel -= SHIELD_COST;
    }
}

// ---------------------------------------------------------------- per-entity update
static void fire_flak(ent_t *src, float speedmul) {
    // aim at where the player will be in T ticks (world coords)
    const float T = 34.0f;
    float sx = src->x + src->w / 2.0f, sy = src->y;
    float tx = G.camx + G.px + SHIP_W / 2.0f + G.speed * T;
    float ty = G.py + 3 + rndf(-10, 10);
    tx += rndf(-14, 14);
    ent_t *f = spawn(E_FLAK, true, sx, sy, 2, 2);
    sfx(SFX_FLAK);
    if (f) { f->vx = (tx - sx) / T * speedmul; f->vy = (ty - sy) / T * speedmul; f->t = (int16_t)(T / speedmul + 6); }
}

static bool is_ground_obj(int t);

static void update_entities(void) {
    const level_t *L = LV();
    float pwx = G.camx + G.px;  // player world x

    for (int i = 0; i < MAX_ENT; i++) {
        ent_t *e = &ents[i];
        if (e->type == E_NONE) continue;
        if (e->flash) e->flash--;
        float sx = ent_sx(e);

        switch (e->type) {
        case E_TANK: {
            // The tank tries to hold station a little ahead of the ship, but it can only
            // change speed slowly. At full throttle the ship gains on it; at cruise it
            // pulls ahead.
            // its top speed sits between cruise and full throttle: open up to catch it
            float top = L->tank_speed * diff();
            if (top > SPEED_FAST - 0.12f) top = SPEED_FAST - 0.12f;
            if (G.level >= 3) {   // later missions: guns it when a bomb is coming down on it
                for (int k = 0; k < MAX_ENT; k++)
                    if (ents[k].type == E_BOMB && ents[k].x > e->x - 20 && ents[k].x < e->x + e->w + 10 && ents[k].y > 70) {
                        top *= 1.2f; break;
                    }
            }
            float want_sx = G.px + TANK_LEAD;
            if (want_sx > SCR_W - 30) want_sx = SCR_W - 30;
            float ship_v = G.speed + G.pvx;                        // ship's ground speed
            float want_v = ship_v + (want_sx - sx) * 0.02f;        // close the gap
            if (want_v > top) want_v = top;
            if (want_v < -TANK_REV) want_v = -TANK_REV;
            float dv = want_v - e->vx;
            if (dv > TANK_ACCEL) dv = TANK_ACCEL;
            if (dv < -TANK_ACCEL) dv = -TANK_ACCEL;
            e->vx += dv;
            e->x += e->vx;
            if (e->x < G.camx - 30) e->x = G.camx - 30;     // never falls far behind
            if (G.level == 3 && --e->t <= 0) {
                // the missile tank: a guided missile off the rail, then a 1 s reload
                float s = e->x - G.camx;
                if (s > 0 && s < SCR_W - 10 && G.alive) {
                    ent_t *m = spawn(E_GMISSILE, false, s + e->w - 7, e->y - 1, 3, 3);
                    if (m) { m->vx = -0.6f; m->vy = -GM_SPEED; m->t = GM_FUEL; sfx(SFX_JET); }
                }
                e->t = GM_RELOAD;
            }
            break;
        }
        case E_GMISSILE:
            if (e->t > 0) {
                // under power: steer toward the ship, but only so hard (dodge it late)
                e->t--;
                float dx = G.px + SHIP_W / 2.0f - e->x, dy = G.py + 3 - e->y;
                float dl = sqrtf(dx * dx + dy * dy) + 0.001f;
                float vl = sqrtf(e->vx * e->vx + e->vy * e->vy) + 0.001f;
                float ux = e->vx / vl, uy = e->vy / vl;
                float cross = ux * dy / dl - uy * dx / dl;          // which way to turn
                float turn = G.alive ? (cross > GM_TURN ? GM_TURN : cross < -GM_TURN ? -GM_TURN : cross) : 0;
                float nx = ux - uy * turn, ny = uy + ux * turn;
                float nl = sqrtf(nx * nx + ny * ny);
                e->vx = nx / nl * GM_SPEED; e->vy = ny / nl * GM_SPEED;
                if (G.frame & 1) explode(e->x - e->vx, e->y - e->vy, RGB(255, 140, 0), RGB(200, 200, 200), 1, 0.3f);
            } else {
                e->vy += 0.12f;                                     // out of fuel: it falls
                e->vx *= 0.98f;
            }
            e->x += e->vx; e->y += e->vy;
            if (e->y + e->h >= GROUND_Y) { boom(e); e->type = E_NONE; }
            break;
        case E_MINITANK:
            e->x += e->vx;
            if (--e->t <= 0) {
                if (sx > 20 && sx < SCR_W && G.alive) fire_flak(e, 0.9f);
                e->t = rndi(70, 140);
            }
            break;
        case E_ICBM:
            if (e->state == 0) {
                float rel = sx - G.px;
                if (L->icbms && rel > 0 && rel < 100 && G.alive && rndi(0, 50) == 0) { e->state = 1; e->vy = -0.3f; }
            } else {
                e->vy -= 0.10f;
                e->y += e->vy;
                if ((G.frame & 1) == 0)
                    explode(sx + 3, e->y + e->h, RGB(255, 140, 0), RGB(200, 200, 200), 1, 0.5f);
                if (e->y + e->h < 0) e->type = E_NONE;
            }
            break;
        case E_JET:
            e->x += e->vx;
            if (L->jets_shoot && e->t > 0 && --e->t == 0 && e->x > G.px + 30) {
                ent_t *b = spawn(E_EBULLET, false, e->x - 4, e->y + 2, 4, 1);
                if (b) { b->vx = -5.5f; b->vy = (G.py + 3 - e->y) / 40.0f; sfx(SFX_FLAK); }
            }
            break;
        case E_BOMBER:
            // once it is behind you it opens the throttle and gets back in front (twice at most)
            if (e->state == 0 && e->aux < 2 && G.alive && e->x + e->w < G.px - 4) { e->state = 1; e->aux++; }
            if (e->state == 1) {
                e->vx += 0.12f; if (e->vx > 2.8f) e->vx = 2.8f;
                if (e->x > G.px + SHIP_W + 50) e->state = 0;
            } else if (e->vx > -0.9f * AIR_X2) {
                e->vx -= 0.08f;
            }
            e->x += e->vx;
            if (--e->t <= 0 && e->x < SCR_W - 10 && e->x > 0) {
                int n = 0;
                for (int k = 0; k < MAX_ENT; k++) n += ents[k].type == E_BALLOON;
                if (n < 5) {
                    ent_t *m = spawn(E_BALLOON, false, e->x + 6, e->y + 5, spr_w(&SPR_BALLOON), SPR_BALLOON.h);
                    if (m) { m->vx = -0.3f; m->vy = 0.3f; m->t = GAME_FPS * 12; }
                }
                e->t = rndi(60, 100);
            }
            break;
        case E_BALLOON:
            // hot-air balloon: drifts up and down, generally following the ship, then floats away
            if (e->t > 0 && G.alive) {
                e->t--;
                float dx = G.px + SHIP_W / 2.0f - (e->x + e->w / 2.0f), dy = G.py - e->y;
                e->vx += dx > 0 ? 0.012f : -0.012f;
                e->vy += dy > 0 ? 0.010f : -0.010f;
                if (e->vx > 0.6f) e->vx = 0.6f;
                if (e->vx < -0.8f) e->vx = -0.8f;
                if (e->vy > 0.45f) e->vy = 0.45f;
                if (e->vy < -0.45f) e->vy = -0.45f;
            } else {
                e->vy -= 0.02f; e->vx = -0.6f;
            }
            e->x += e->vx;
            e->y += e->vy + (((G.frame + i * 13) % 80) < 40 ? 0.25f : -0.25f);   // the bob
            if (e->y + e->h > GROUND_Y - 2) { e->y = GROUND_Y - 2 - e->h; e->vy = -0.2f; }
            break;
        case E_MOTHER:
            e->x += e->vx;
            if (e->t > 0 && e->x < e->t) {
                ent_t *c = spawn(E_CRATE, false, e->x + 6, e->y + e->h, spr_w(&SPR_CRATE), SPR_CRATE.h);
                if (c) { c->vx = -0.35f; c->vy = 0.38f; }
                e->t = 0;
            }
            break;
        case E_CRATE: {
            // a missed care package goes off where it lands and burns along the ground
            e->x += e->vx; e->y += e->vy;
            float wx = e->x + G.camx;
            bool landed = e->y + e->h >= GROUND_Y;
            for (int k = 0; k < MAX_ENT && !landed; k++)
                if (is_ground_obj(ents[k].type) && !(ents[k].type == E_ICBM && ents[k].state == 1) &&
                    overlap(wx + 2, e->y + 7, e->w - 4, 4, ents[k].x, ents[k].y, ents[k].w, ents[k].h)) landed = true;
            if (landed) {
                explode(sx + 5, e->y + e->h, RGB(255, 140, 0), RGB(255, 230, 40), 16, 1.6f);
                ground_fire(wx + e->w / 2.0f, (e->vx + G.speed) * 0.5f);
                e->type = E_NONE;
            }
            break;
        }
        case E_PBULLET:
            e->x += e->vx;
            if (--e->t <= 0) e->type = E_NONE;
            break;
        case E_EBULLET:
            e->x += e->vx; e->y += e->vy;
            break;
        case E_BOMB:
            e->vx *= 0.992f;
            e->vy += 0.12f;
            e->x += e->vx; e->y += e->vy;
            e->t++;
            if (e->y + e->h >= GROUND_Y) {
                explode(e->x + e->w / 2.0f - G.camx, GROUND_Y - 1, RGB(255, 230, 40), RGB(140, 80, 30), 10, 1.4f);
                ground_fire(e->x + e->w / 2.0f, e->vx * 0.9f);
                e->type = E_NONE;
            }
            break;
        case E_FIRE:
            // slides with the bomb's momentum, ground friction slows it, then it burns out
            e->vx *= 0.95f;
            e->x += e->vx;
            if ((G.frame & 3) == 0)
                explode(e->x + rndf(0, e->w) - G.camx, GROUND_Y - rndf(2, 8) * e->t / FIRE_TICKS, RGB(110, 110, 120), RGB(255, 140, 0), 1, 0.3f);
            if (--e->t <= 0) e->type = E_NONE;
            break;
        case E_FLAK:
            e->x += e->vx; e->y += e->vy;
            if (--e->t <= 0) { explode(e->x - G.camx, e->y, RGB(255, 255, 255), RGB(160, 160, 160), 6, 0.9f); e->type = E_NONE; }
            break;
        default: break;
        }
        if (e->type == E_NONE) continue;

        // cull
        sx = ent_sx(e);
        if (sx + e->w < -40 || sx > SCR_W + 80 || e->y > SCR_H + 10 || e->y < -60) {
            if (e->target) {
                // passed the target: it comes around again further on
                G.target_up = false;
                G.target_due = G.camx + 500;
            }
            e->type = E_NONE;
        }
    }
    (void)pwx;
}

// ---------------------------------------------------------------- collisions
static bool is_ground_obj(int t) {
    return t == E_TREE || t == E_HOUSE || t == E_TOWER || t == E_CACTUS || t == E_RADAR || t == E_ICBM ||
           t == E_BIGICBM || t == E_HQ || t == E_TANK || t == E_MINITANK;
}
static int ground_points(int t) {
    switch (t) {
    case E_TREE: case E_CACTUS: return 10;
    case E_HOUSE: return 30;
    case E_TOWER: return 50;
    case E_ICBM: return 100;
    case E_MINITANK: return 200;
    default: return 50;
    }
}

static void collisions(void) {
    for (int i = 0; i < MAX_ENT; i++) {
        ent_t *a = &ents[i];
        if (a->type == E_PBULLET) {
            for (int j = 0; j < MAX_ENT && a->type; j++) {
                ent_t *b = &ents[j];
                int t = b->type;
                if (!(t == E_JET || t == E_BOMBER || t == E_BALLOON || t == E_CRATE || (t == E_ICBM && b->state == 1) || t == E_EBULLET || t == E_GMISSILE))
                    continue;
                if (overlap(a->x, a->y - 1, a->w, 3, ent_sx(b), b->y, b->w, b->h)) {
                    a->type = E_NONE;
                    int pts = t == E_JET ? 100 : t == E_BOMBER ? 150 : t == E_ICBM ? 150 : t == E_GMISSILE ? 50 : t == E_CRATE ? 0 : 20;
                    damage(b, pts);
                }
            }
        } else if (a->type == E_BOMB) {
            for (int j = 0; j < MAX_ENT && a->type; j++) {
                ent_t *b = &ents[j];
                if (!is_ground_obj(b->type) || (b->type == E_ICBM && b->state == 1)) continue;
                if (!overlap(a->x, a->y, a->w, a->h, b->x, b->y, b->w, b->h)) continue;
                a->type = E_NONE;
                if (b->type == E_TREE || b->type == E_CACTUS) {
                    // caught in the branches: a dud, no explosion
                    explode(a->x - G.camx, a->y, RGB(60, 220, 60), RGB(20, 130, 40), 5, 0.6f);
                    sfx(SFX_THUD);
                } else {
                    // goes off on contact; the blast drops to the ground and slides on
                    explode(a->x - G.camx, a->y, RGB(255, 140, 0), RGB(255, 230, 40), 8, 1.4f);
                    ground_fire(a->x + a->w / 2.0f, a->vx * 0.9f);
                }
            }
        } else if (a->type == E_FIRE) {
            for (int j = 0; j < MAX_ENT && a->type == E_FIRE; j++) {
                ent_t *b = &ents[j];
                if (!is_ground_obj(b->type) || (b->type == E_ICBM && b->state == 1)) continue;
                if (b->type == E_TREE || b->type == E_CACTUS) continue;   // indestructible: the fire slides past
                if (b->burnt == (uint8_t)a->state) continue;
                if (!overlap(a->x, a->y, a->w, a->h, b->x, b->y, b->w, b->h)) continue;
                b->burnt = (uint8_t)a->state;
                damage(b, ground_points(b->type));
                if (G.state != GS_PLAY) return;   // that was the mission target
            }
        }
    }

    // jets blunder into the supply crate: hitting the parachute drops the package
    // like a bomb (it can even kill the target); hitting the package blows it up
    for (int i = 0; i < MAX_ENT; i++) {
        ent_t *c = &ents[i];
        if (c->type != E_CRATE) continue;
        for (int j = 0; j < MAX_ENT && c->type == E_CRATE; j++) {
            ent_t *jt = &ents[j];
            if (jt->type != E_JET || !overlap(jt->x, jt->y, jt->w, jt->h, c->x, c->y, c->w, c->h)) continue;
            boom(jt); jt->type = E_NONE;
            if (jt->y + jt->h <= c->y + 8) {
                // chute torn: package falls, in world coordinates, as a bomb
                float wx = c->x + 3 + G.camx, wy = c->y + 8, vx = c->vx + G.speed, vy = c->vy;
                explode(c->x + 5, c->y + 3, RGB(255, 255, 255), RGB(230, 30, 30), 10, 0.8f);
                c->type = E_NONE;
                ent_t *b = spawn(E_BOMB, true, wx, wy, 5, 3);
                if (b) { b->vx = vx; b->vy = vy; b->state = 1; }
            } else {
                explode(c->x + 5, c->y + 9, RGB(255, 230, 40), RGB(255, 140, 0), 20, 1.6f);
                c->type = E_NONE;
            }
        }
    }

    // the supply plane is lost if a balloon or a bomber flies into it
    for (int i = 0; i < MAX_ENT; i++) {
        ent_t *m = &ents[i];
        if (m->type != E_MOTHER) continue;
        for (int j = 0; j < MAX_ENT && m->type == E_MOTHER; j++) {
            ent_t *b = &ents[j];
            if ((b->type != E_BALLOON && b->type != E_BOMBER) || !overlap(m->x, m->y, m->w, m->h, b->x, b->y, b->w, b->h)) continue;
            explode(m->x + m->w / 2.0f, m->y + 3, RGB(170, 60, 255), RGB(255, 140, 0), 30, 2.0f);
            sfx(SFX_BIGBOOM);
            m->type = E_NONE;
            if (b->type == E_BALLOON) b->type = E_NONE;
        }
    }

    if (!G.alive) return;
    float px = G.px + 2, py = G.py + 1;
    int pw = SHIP_W - 4, ph = SHIP_H - 2;
    for (int i = 0; i < MAX_ENT; i++) {
        ent_t *e = &ents[i];
        int t = e->type;
        if (t == E_NONE || t == E_PBULLET || t == E_BOMB || t == E_MOTHER || t == E_FIRE) continue;
        if (!overlap(px, py, pw, ph, ent_sx(e), e->y, e->w, e->h)) continue;
        if (t == E_CRATE) {
            G.fuel = FUEL_MAX; G.bombs = BOMBS_MAX;
            sfx(SFX_CRATE);
            add_score(50);
            explode(ent_sx(e) + 5, e->y + 5, RGB(60, 230, 255), RGB(255, 255, 255), 16, 1.5f);
            e->type = E_NONE;
            continue;
        }
        if (G.shield > 0) {
            // shield rams through anything that flies; ground clutter just passes
            if (t == E_JET || t == E_BOMBER || t == E_BALLOON || t == E_FLAK || t == E_EBULLET || t == E_GMISSILE || (t == E_ICBM && e->state == 1)) {
                if (e->target) continue;
                boom(e); add_score(t == E_JET ? 100 : 20); e->type = E_NONE;
            }
            continue;
        }
        if (G.invuln > 0) continue;
        if (t == E_FLAK || t == E_EBULLET || t == E_BALLOON || t == E_GMISSILE) e->type = E_NONE;
        kill_player();
        return;
    }
}

// ---------------------------------------------------------------- particles & stars
static void update_fx(void) {
    for (int i = 0; i < MAX_PART; i++) {
        part_t *p = &parts[i];
        if (!p->life) continue;
        p->life--;
        p->x += p->vx; p->y += p->vy; p->vy += 0.08f;
        if (p->y >= GROUND_Y) { p->y = GROUND_Y - 1; p->vy *= -0.3f; p->vx *= 0.6f; }
    }
}
static void init_stars(void) {
    for (int i = 0; i < NSTARS; i++) {
        stars[i].x = (int16_t)rndi(0, SCR_W - 1);
        stars[i].y = (int16_t)rndi(HUD_H, GROUND_Y - 4);
        stars[i].layer = (uint8_t)rndi(1, 3);
    }
}

// ---------------------------------------------------------------- attract mode
static void hs_insert(void) {
    if (G.score == 0) return;
    int k = NHS;
    while (k > 0 && G.score > hs[k - 1].score) k--;
    if (k >= NHS) return;
    memmove(&hs[k + 1], &hs[k], (NHS - 1 - k) * sizeof hs[0]);
    hs[k].score = G.score; hs[k].level = (uint8_t)G.level; hs[k].loop = (uint8_t)G.loop;
    G.hiscore = hs[0].score;
}

static void attract_page(int st, int ticks) {
    G.demo = false;
    clear_world();
    G.state = st; G.timer = ticks;
    G.alive = false; G.speed = SPEED_SLOW;
}

static void demo_start(int lvl) {
    G.demo = true;
    G.score = 0; G.lives = 1; G.loop = 0;
    start_level(lvl);
}

static void demo_next(void) {
    if (G.level < 4) demo_start(G.level + 1);
    else attract_page(GS_LOGO, LOGO_TICKS);
}

static void to_title(void) {
    G.demo = false;
    clear_world();
    G.state = GS_TITLE; G.idle = 0;
    G.alive = true; G.px = SHIP_X_SLOW; G.thr = 0; G.py = 60;
}

// Where would a bomb dropped right now come down (world x), and what does it hit first?
// Returns the entity it lands on (NULL for open ground) and the impact x.
static const ent_t *predict_bomb(float *impact_x) {
    float bx = G.camx + G.px + 7, by = G.py + SHIP_H, vx = G.speed + G.pvx, vy = 0.4f + G.pvy;
    for (int t = 1; t < 90; t++) {
        vx *= 0.992f; vy += 0.12f; bx += vx; by += vy;
        for (int i = 0; i < MAX_ENT; i++) {
            const ent_t *e = &ents[i];
            if (!is_ground_obj(e->type) || (e->type == E_ICBM && e->state == 1)) continue;
            float ex = e->x + e->vx * t;              // moving tanks
            if (bx + 4 > ex && bx < ex + e->w && by + 4 >= e->y) { *impact_x = bx; return e; }
        }
        if (by + 4 >= GROUND_Y) { *impact_x = bx; return NULL; }
    }
    *impact_x = bx;
    return NULL;
}

static bool worth_bombing(int t) {
    return t == E_HOUSE || t == E_TOWER || t == E_RADAR || t == E_ICBM || t == E_BIGICBM || t == E_HQ ||
           t == E_TANK || t == E_MINITANK;
}

// The attract-mode pilot: cruises high shooting at aircraft, drops to the bomb line
// for anything worth bombing, hops over radio towers and shields when cornered.
static void demo_pilot(input_t *in) {
    memset(in, 0, sizeof *in);
    if (!G.alive) return;
    float want_y = 44, want_x = 46;
    const ent_t *aim = NULL; float aim_d = 1e9f;
    bool tower_ahead = false;
    for (int i = 0; i < MAX_ENT; i++) {
        const ent_t *e = &ents[i];
        if (e->type == E_NONE) continue;
        float sx = ent_sx(e), dx = sx - G.px;
        if (e->type == E_TOWER && dx > -SHIP_W - 2 && dx < 46) tower_ahead = true;
        if (worth_bombing(e->type) && e->world && dx > -10 && dx < 150) {
            float d = dx + (e->target ? -80 : 0);    // the mission target comes first
            if (d < aim_d) { aim_d = d; aim = e; }
        }
        // threats: get out of their way, shield if it is too late
        bool threat = e->type == E_FLAK || e->type == E_EBULLET || e->type == E_BALLOON || e->type == E_JET ||
                      e->type == E_BOMBER || e->type == E_GMISSILE || (e->type == E_ICBM && e->state == 1);
        if (threat) {
            float dy = e->y + e->h / 2.0f - (G.py + 3);
            if (dx > -6 && dx < 26 && dy > -10 && dy < 10 && G.shield == 0 && G.fuel > SHIELD_COST) in->b = true;
            // gun the aircraft when level with them and the bay is shut
            if ((e->type == E_JET || e->type == E_BOMBER || e->type == E_BALLOON) && dx > 0 && dx < 200 && G.bay == 0 &&
                dy > -4 && dy < 4) in->a = (G.frame & 1) != 0;
            if ((e->type == E_JET || e->type == E_BOMBER) && dx > 20 && dx < 200 && !aim) want_y = e->y + e->h / 2.0f - 3;
        }
    }
    if (aim) {
        want_y = BOMB_LINE + 4;                       // low enough for the bay to open
        if (tower_ahead) want_y = BOMB_LINE - 14;     // hop the tower (doors are still open a moment)
        float ix;
        const ent_t *hit = predict_bomb(&ix);
        bool good = hit == aim || (!hit && ix > aim->x - 22 && ix < aim->x + aim->w);   // fire slides on into it
        if (hit && (hit->type == E_TREE || hit->type == E_CACTUS)) good = false;      // would be caught
        if (good && G.bay > 0) in->a = true;
        // walk the impact point onto the target
        if (ix < aim->x - 10) want_x = G.px + 20; else if (ix > aim->x + aim->w) want_x = G.px - 20;
        else want_x = G.px;
    } else if (tower_ahead && G.py > BOMB_LINE - 12) {
        want_y = BOMB_LINE - 14;
    }
    if (want_y < SHIP_MIN_Y + 4) want_y = SHIP_MIN_Y + 4;
    if (G.py < want_y - 2) in->down = true; else if (G.py > want_y + 2) in->up = true;
    if (G.px < want_x - 3) in->right = true; else if (G.px > want_x + 3) in->left = true;
}

// ---------------------------------------------------------------- main step
static void step_play(const input_t *in) {
    const level_t *L = LV();
    player_input(in);
    G.camx += G.speed;

    if (G.invuln > 0) G.invuln--;
    if (G.shield > 0) G.shield--;

    // scenery
    while (G.next_ground < G.camx + SCR_W + 20) {
        bool place_target = !G.target_up && L->target != E_TANK && G.camx >= G.target_due;
        if (place_target) {
            spawn_target(G.next_ground + 10);
            G.next_ground += 70;
        } else {
            spawn_ground(G.next_ground);
            G.next_ground += (float)rndi(28, 72);
        }
    }
    if (L->target == E_TANK && !G.target_up && G.state == GS_PLAY) spawn_tank(G.camx + SCR_W + 8);   // rolls in already at cruise speed

    spawn_air();
    update_entities();
    if (G.state != GS_PLAY) return;   // target destroyed during update
    collisions();

    if (G.demo) {
        // 15 s per mission, or until the ship has been shot down and its explosion played out
        if (++G.demo_t >= DEMO_TICKS || (!G.alive && G.respawn < 30)) { demo_next(); return; }
    }
    if (!G.alive) {
        if (--G.respawn <= 0) {
            if (G.lives <= 0) { G.state = GS_OVER; G.timer = 150; sfx(SFX_OVER); hs_insert(); return; }
            G.alive = true; G.px = SHIP_X_SLOW; G.thr = 0; G.py = 30; G.pvy = 0; G.bay = 0; G.invuln = 75;
            G.fuel = FUEL_MAX; G.bombs = BOMBS_MAX;
            // clear immediate threats
            for (int i = 0; i < MAX_ENT; i++) {
                int t = ents[i].type;
                if (t == E_FLAK || t == E_EBULLET || t == E_BALLOON || t == E_GMISSILE) ents[i].type = E_NONE;
            }
        }
    }
}

static void sky_init(uint32_t seed) {
    memset(&G, 0, sizeof G);
    G.hiscore = hs[0].score;
    rng_s = seed ? seed : 0x12345678u;
    init_stars();
    G.state = GS_TITLE;
    G.title_sel = 0;
    G.camx = 0; G.speed = SPEED_SLOW; G.thr = 0;
    G.px = SHIP_X_SLOW; G.thr = 0; G.py = 60;
}

static bool sky_tick(const input_t *in_raw) {
    G.frame++;
    bool any = in_raw->a || in_raw->b || in_raw->start || in_raw->up || in_raw->down || in_raw->left || in_raw->right;
    bool any_edge = (in_raw->a && !G.prev_a) || (in_raw->b && !G.prev_b) || (in_raw->start && !G.prev_start);
    // attract mode (demo flights and the logo/score pages): any button goes back to the title
    if ((G.demo || G.state >= GS_LOGO) && any_edge) {
        to_title();
        G.prev_a = in_raw->a; G.prev_b = in_raw->b; G.prev_start = in_raw->start;
        sfx_engine(0, false, false);
        return false;
    }
    quiet = G.demo || G.state >= GS_LOGO;
    input_t pilot;
    const input_t *in = in_raw;
    if (G.demo) { demo_pilot(&pilot); in = &pilot; }
    bool a_edge = in->a && !G.prev_a;
    bool start_edge = in->start && !G.prev_start;

    switch (G.state) {
    case GS_TITLE:
        G.camx += 1.0f;
        if (in->up && !G.prev_up && G.title_sel > 0) G.title_sel--;
        if (in->down && !G.prev_down && G.title_sel < 4) G.title_sel++;
        if (a_edge || start_edge) { rng_s ^= G.frame * 2654435761u; new_game(G.title_sel); }
        if (in->b && !G.prev_b) { G.prev_b = true; return true; }   // back to the game menu
        if (any) G.idle = 0;
        else if (++G.idle >= TITLE_IDLE) demo_start(0);
        break;
    case GS_INTRO:
        G.camx += 1.0f;
        if (--G.timer <= 0 || a_edge) { G.state = GS_PLAY; G.prev_a = in->a; G.prev_b = in->b; G.prev_start = in->start; return false; }
        break;
    case GS_PLAY:
        step_play(in);
        break;
    case GS_CLEAR:
        G.speed += (SPEED_FAST * 1.5f - G.speed) * 0.05f;
        G.camx += G.speed;
        while (G.next_ground < G.camx + SCR_W + 20) { spawn_ground(G.next_ground); G.next_ground += (float)rndi(28, 72); }
        update_entities();
        if (G.alive && G.py > -SHIP_H - 4) {
            // pull up, then accelerate up and to the right off the screen
            if (G.bay > 0) G.bay--;
            G.pvy -= 0.09f * AIR_X2; if (G.pvy < -3.5f * AIR_X2) G.pvy = -3.5f * AIR_X2;
            if (G.timer < 105) { G.pvx += 0.12f * AIR_X2; if (G.pvx > 5.0f * AIR_X2) G.pvx = 5.0f * AIR_X2; }
            G.py += G.pvy; G.px += G.pvx;
            if (G.px > SCR_W + 4) G.py = -SHIP_H - 10;
            explode(G.px - 1, G.py + 3, RGB(255, 230, 40), RGB(255, 140, 0), 1, 0.4f);  // afterburner trail
        }
        if (--G.timer <= 0) {
            add_score(G.fuel / 10);
            if (G.demo) demo_next();
            else if (G.level == 4) { G.state = GS_WIN; G.timer = 210; }
            else start_level(G.level + 1);
        }
        break;
    case GS_OVER:
        G.camx += 0.6f;
        if (--G.timer <= 0 || (G.timer < 110 && (a_edge || start_edge))) to_title();
        break;
    case GS_WIN:
        G.camx += 1.0f;
        if (--G.timer <= 0) { G.loop++; G.lives++; start_level(0); }
        break;
    case GS_LOGO:
        G.camx += 1.0f;
        if (--G.timer <= 0) attract_page(GS_SCORES, SCORES_TICKS);
        break;
    case GS_SCORES:
        G.camx += 1.0f;
        if (--G.timer <= 0) attract_page(GS_POINTS, POINTS_TICKS);
        break;
    case GS_POINTS:
        G.camx += 1.0f;
        if (--G.timer <= 0) to_title();
        break;
    }
    sfx_engine(G.speed, G.bay > 0, !G.demo && (G.state == GS_PLAY || G.state == GS_CLEAR) && G.alive && G.py > -SHIP_H);
    update_fx();
    if (G.demo) in = in_raw;      // edge detection follows the real buttons
    G.prev_a = in->a; G.prev_b = in->b; G.prev_start = in->start; G.prev_up = in->up; G.prev_down = in->down;
    return false;
}

// the music that fits the screen: the title theme, one tune per mission, a victory
// lap; the jingles (start, clear, game over) and the attract-mode demo play alone
static const tune_t *sky_tune(void) {
    if (G.demo || G.state >= GS_LOGO) return NULL;
    switch (G.state) {
    case GS_TITLE: return &SKY_TITLE;
    case GS_PLAY:  return SKY_MISSION[G.level];
    case GS_WIN:   return &SKY_WIN;
    default:       return NULL;
    }
}

static bool sky_step(const input_t *in) {
    bool menu = sky_tick(in);
    music(menu ? NULL : sky_tune());
    return menu;
}

// ---------------------------------------------------------------- render
// ---------------------------------------------------------------- scale-2 detail
// Everything below only runs at gfx_scale 2; at scale 1 the original pset code is used.
static uint16_t rgb_of(int r, int g, int b) {
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;
    return RGB(r, g, b);
}
static void c_split(uint16_t c, int *r, int *g, int *b) {
    *r = ((c >> 11) & 31) * 255 / 31; *g = ((c >> 5) & 63) * 255 / 63; *b = (c & 31) * 255 / 31;
}
static uint16_t c_mul(uint16_t c, int k) {                 // brightness k/16
    int r, g, b; c_split(c, &r, &g, &b);
    return rgb_of(r * k / 16, g * k / 16, b * k / 16);
}
static uint16_t c_mix(uint16_t a, uint16_t b, int k, int n) {   // a + (b - a) * k / n
    int r1, g1, b1, r2, g2, b2; c_split(a, &r1, &g1, &b1); c_split(b, &r2, &g2, &b2);
    return rgb_of(r1 + (r2 - r1) * k / n, g1 + (g2 - g1) * k / n, b1 + (b2 - b1) * k / n);
}
static uint32_t hash2(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u ^ (b + 0x9e3779b9u) * 40503u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    return h;
}
static void hrect(int hx, int hy, int w, int h, uint16_t c) {     // framebuffer-pixel rectangle
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) hpset(hx + i, hy + j, c);
}
static uint16_t fire_ramp(float t) {                               // 0 white-hot .. 1 red tip
    static const int st[5][3] = {{255, 255, 235}, {255, 235, 60}, {255, 150, 0}, {235, 50, 10}, {150, 20, 10}};
    if (t < 0) t = 0;
    if (t > 0.999f) t = 0.999f;
    float f = t * 4.0f; int i = (int)f; float u = f - (float)i;
    return rgb_of((int)(st[i][0] + (st[i + 1][0] - st[i][0]) * u), (int)(st[i][1] + (st[i + 1][1] - st[i][1]) * u),
                  (int)(st[i][2] + (st[i + 1][2] - st[i][2]) * u));
}

static void draw_tower_hd(int x, int y, int h, uint16_t tint) {
    const uint16_t RED = RGB(230, 30, 30), WHT = RGB(235, 235, 240);
    int cx = x * 2 + 7, top = y * 2;                 // cx: the edge between the two centre columns
    for (int hy = 4; hy < h * 2; hy++) {
        int j = hy / 2, band = (j / 6) & 1;
        uint16_t c = tint ? tint : band ? WHT : RED;
        uint16_t lit = tint ? tint : c_mix(c, RGB(255, 255, 255), 5, 16), shd = tint ? tint : c_mul(c, 11);
        int W = (int)(2.0f * (1.0f + (hy * 0.5f * 2.0f) / h) + 1.0f + 0.5f);
        hpset(cx - W, top + hy, lit); hpset(cx - W + 1, top + hy, c);
        hpset(cx + W - 2, top + hy, c); hpset(cx + W - 1, top + hy, shd);
        if (j % 6 == 0 || hy == 4) {                 // horizontal girders
            for (int i = -W + 1; i < W - 1; i++) hpset(cx + i, top + hy, (hy & 1) ? shd : lit);
        }
    }
    // cross bracing between the girders
    for (int j0 = 2; j0 < h; j0 += (j0 == 2 ? 4 : 6)) {
        int j1 = j0 == 2 ? 6 : j0 + 6;
        if (j1 > h) j1 = h;
        int ha = (j0 == 2 ? 6 : j0 * 2 + 2), hb = j1 * 2 - 1;
        if (hb <= ha) continue;
        uint16_t c = tint ? tint : (((j0 / 6) & 1) ? c_mul(WHT, 11) : c_mul(RED, 12));
        if (j0 == 2) c = tint ? tint : c_mul(RED, 12);
        for (int hy = ha; hy <= hb; hy++) {
            int Wa = (int)(2.0f * (1.0f + (ha * 1.0f) / h) + 1.5f), Wb = (int)(2.0f * (1.0f + (hb * 1.0f) / h) + 1.5f);
            float t = (float)(hy - ha) / (float)(hb - ha);
            int xl = cx - Wa + 2 + (int)((float)(Wb + Wa - 4) * t + 0.5f);
            int xr = cx + Wa - 3 - (int)((float)(Wb + Wa - 4) * t + 0.5f);
            hpset(xl, top + hy, c); hpset(xr, top + hy, c);
        }
    }
    // mast and beacon
    uint16_t mc = tint ? tint : WHT;
    hrect(cx - 1, top + 2, 2, 2, mc);
    hpset(cx - 1, top + 2, tint ? tint : RGB(255, 255, 255));
    bool on = (G.frame & 16) != 0;
    uint16_t bc = tint ? tint : on ? RGB(255, 60, 50) : RGB(110, 10, 10);
    if (on && !tint) { ring_f(x + 3.5f, y + 0.5f, 2.2f, RGB(110, 15, 15)); disc_f(x + 3.5f, y + 0.5f, 1.5f, RGB(190, 25, 25)); }
    disc_f(x + 3.5f, y + 0.5f, 0.9f, bc);
    if (on && !tint) hpset(cx - 1, top, RGB(255, 200, 190));
}

static void draw_icbm_hd(int x, int y, int w, int h, uint16_t tint, bool big) {
    int cx = x + w / 2, body = big ? 2 : 1, mid = cx * 2 + 1, bw = 2 * body + 1;
    int finy = 2 * (h - 6);
    int fmax = 2 * body + 7;
    for (int hy = 0; hy < 2 * h; hy++) {
        int j = hy / 2;
        float hwf = (float)bw;
        bool nose = hy < 8;
        if (nose) hwf = (float)bw * sqrtf(((float)hy + 0.6f) / 8.6f);
        int hw = (int)(hwf + 0.5f); if (hw < 1) hw = 1;
        int fw = hw;
        if (hy >= finy) fw = bw + (int)((float)(fmax - bw) * (float)(hy - finy + 1) / (float)(2 * h - finy) + 0.5f);
        bool band = !nose && j >= 4 && j % 7 == 3;
        for (int hx = mid - fw; hx < mid + fw; hx++) {
            int dxp = hx - mid;                               // -fw .. fw-1
            bool core = dxp >= -hw && dxp < hw;
            float t = ((float)dxp + 0.5f) / (float)hw;
            uint16_t c;
            if (core) {
                int tone = t < -0.55f ? 0 : t < 0.1f ? 1 : t < 0.6f ? 2 : 3;
                static const int k[4] = {16, 14, 11, 8};
                uint16_t base = nose ? RGB(235, 40, 35) : band ? (big ? RGB(255, 230, 40) : RGB(50, 100, 255)) : RGB(245, 245, 250);
                c = c_mul(base, k[tone]);
                if (tone == 0 && nose) c = RGB(255, 130, 120);
                if (tone == 0 && !nose && !band) c = RGB(255, 255, 255);
                if (nose && hy == 7) c = c_mul(c, 12);      // seam under the nose cone
                if (!nose && !band && (hy == 8 + 0 || (j % 7 == 2 && (hy & 1) == 0 && j >= 4))) c = c_mul(c, 12);
                if (hy >= 2 * h - 2) c = (dxp >= -hw + 1 && dxp < hw - 1) ? RGB(60, 60, 72) : RGB(130, 130, 145);   // nozzle
            } else {
                int out = dxp < 0 ? -dxp - hw : dxp - hw;       // 0 = against the body
                c = dxp < 0 ? RGB(165, 165, 180) : RGB(105, 105, 120);
                if (out == fw - hw - 1) c = dxp < 0 ? RGB(205, 205, 218) : RGB(80, 80, 95);   // lit / shaded fin edge
            }
            if (tint) c = tint;
            hpset(hx, y * 2 + hy, c);
        }
    }
}

// Bomb: shaded and outlined at framebuffer resolution
static bool bomb_px(float px, float py, float c, float s, float lit, uint16_t *out) {
    float lx = px * c + py * s, ly = -px * s + py * c, al = ly < 0 ? -ly : ly;
    float v = (ly / 1.3f) * (lit > 0 ? 1.0f : -1.0f);
    if (lx >= -1.9f && lx <= 1.0f && al <= 1.3f) {
        *out = v > 0.55f ? RGB(250, 250, 255) : v > 0.1f ? RGB(205, 205, 220) : v > -0.5f ? RGB(160, 160, 178) : RGB(100, 100, 118);
        return true;
    }
    if (lx > 1.0f && lx <= 2.8f) {
        float u = (lx - 1.0f) / 1.8f, hw = 1.3f * sqrtf(1.0f - u * u);
        if (al <= hw) { *out = v > 0.1f ? RGB(255, 180, 40) : v > -0.5f ? RGB(255, 140, 0) : RGB(200, 90, 0); return true; }
        return false;
    }
    if (lx >= -2.6f && lx < -1.9f && al <= 0.45f) { *out = RGB(110, 110, 125); return true; }
    if (lx >= -3.7f && lx < -2.4f && al <= 0.5f + (-2.4f - lx)) {
        *out = v > 0.1f ? RGB(255, 170, 30) : v > -0.5f ? RGB(255, 140, 0) : RGB(200, 90, 0); return true;
    }
    return false;
}
static void draw_bomb_hd(int cx, int cy, int age) {
    float a = age / 22.0f; if (a > 1) a = 1;
    float dx = 1.0f - a, dy = a, n = sqrtf(dx * dx + dy * dy), c = dx / n, s = dy / n;
    float lit = -s * -0.6f + c * -0.8f;                 // does the +across side face the light (top-left)?
    for (int hy = (cy - 6) * 2; hy <= (cy + 6) * 2 + 1; hy++)
        for (int hx = (cx - 6) * 2; hx <= (cx + 6) * 2 + 1; hx++) {
            float px = ((float)hx + 0.5f) * 0.5f - ((float)cx + 0.5f), py = ((float)hy + 0.5f) * 0.5f - ((float)cy + 0.5f);
            uint16_t col;
            if (!bomb_px(px, py, c, s, lit, &col)) continue;
            uint16_t t;
            if (!bomb_px(px - 0.5f, py, c, s, lit, &t) || !bomb_px(px + 0.5f, py, c, s, lit, &t) ||
                !bomb_px(px, py - 0.5f, c, s, lit, &t) || !bomb_px(px, py + 0.5f, c, s, lit, &t)) col = c_mul(col, 9);
            hpset(hx, hy, col);
        }
}

static void draw_fire_hd(const ent_t *e, int sx) {
    float k = (float)e->t / FIRE_TICKS;
    float hf[FIRE_W];
    for (int i = 0; i < e->w && i < FIRE_W; i++) {
        uint32_t h32 = (uint32_t)(i * 2654435761u) ^ (G.frame * 40503u) ^ ((uint32_t)e->state << 20);
        h32 ^= h32 >> 13;
        int edge = i < 3 ? i : e->w - 1 - i < 3 ? e->w - 1 - i : 3;
        hf[i] = ((float)(FIRE_H - 3 + (int)(h32 % 4)) * k * (0.55f + 0.15f * (float)edge));
    }
    int W = e->w < FIRE_W ? e->w : FIRE_W;
    for (int hx = 0; hx < W * 2; hx++) {
        float fi = ((float)hx + 0.5f) * 0.5f - 0.5f;
        int i0 = (int)floorf(fi); float fr = fi - (float)i0;
        int i1 = i0 + 1; if (i0 < 0) i0 = 0; if (i1 > W - 1) i1 = W - 1;
        float hh = hf[i0] + (hf[i1] - hf[i0]) * fr;
        uint32_t hz = hash2((uint32_t)hx + (uint32_t)e->state * 31u, G.frame >> 1);
        float tongue = 1.0f - 0.22f * (float)((int)(hz % 5u)) / 4.0f;
        int hgt = (int)(hh * 2.0f * tongue + 0.5f);
        for (int j = 0; j < hgt; j++) {
            float r = (float)j / (float)(hgt > 1 ? hgt : 1);
            if (k < 0.4f) r += (0.4f - k) * 1.2f;
            uint16_t col = fire_ramp(r * 0.9f);
            if ((hash2((uint32_t)hx * 7u + (uint32_t)j, G.frame) & 7u) == 0 && j > 1) col = fire_ramp(r * 0.9f + 0.18f);
            hpset(sx * 2 + hx, GROUND_Y * 2 - 1 - j, col);
        }
    }
    // a few sparks rising off the blast
    for (int q = 0; q < 3; q++) {
        uint32_t hz = hash2((uint32_t)e->state * 13u + (uint32_t)q, G.frame / 3);
        int hx = (int)(hz % (uint32_t)(W * 2));
        int rise = (int)((hz >> 8) % 8u) + 6;
        if (k * 14.0f > (float)rise * 0.55f) hpset(sx * 2 + hx, GROUND_Y * 2 - 1 - (int)(k * 14.0f) - rise / 2, (q & 1) ? RGB(255, 230, 60) : RGB(255, 150, 20));
    }
}

static void draw_shield_hd(int x, int y) {
    float cx = (float)(x + SHIP_W / 2) + 0.5f, cy = (float)(y + 3) + 0.5f, rx = 13.5f, ry = 7.5f;
    uint16_t c = (G.shield > 8 || (G.frame & 2)) ? RGB(60, 230, 255) : RGB(40, 90, 255);
    uint16_t c2 = (G.shield > 8 || (G.frame & 2)) ? RGB(20, 110, 170) : RGB(20, 40, 130);
    for (int i = 0; i < 160; i++) {
        float t = (float)i * (6.2831853f / 160.0f);
        float ca = cosf(t), sa = sinf(t);
        if (((i + (int)G.frame * 2) & 7) < 2) continue;      // shimmer
        pset_f(cx + ca * rx, cy + sa * ry, c);
        pset_f(cx + ca * (rx - 0.5f), cy + sa * (ry - 0.5f), c2);
    }
    for (int i = 0; i < 4; i++) {                            // glints travelling round the bubble
        float t = ((float)G.frame * 0.19f) + (float)i * 1.5707963f;
        disc_f(cx + cosf(t) * rx, cy + sinf(t) * ry, 0.5f, RGB(230, 255, 255));
    }
}
static void draw_missile_hd(const ent_t *e, int sx, int y) {
    float vl = sqrtf(e->vx * e->vx + e->vy * e->vy) + 0.001f, ux = e->vx / vl, uy = e->vy / vl;
    float cx = (float)sx + 1.5f, cy = (float)y + 1.5f, px = -uy, py = ux;     // centre, perpendicular
    if (e->t > 0) {                                                            // exhaust flame
        float len = 2.6f + (float)(G.frame & 1) * 0.9f + (float)((G.frame >> 1) & 1) * 0.5f;
        for (float t = 2.2f; t < 2.2f + len; t += 0.25f) {
            float f = (t - 2.2f) / len, r = 0.75f * (1.0f - f) + 0.12f;
            disc_f(cx - ux * t, cy - uy * t, r, f < 0.35f ? RGB(255, 235, 80) : f < 0.7f ? RGB(255, 150, 0) : RGB(220, 50, 10));
        }
        disc_f(cx - ux * 2.3f, cy - uy * 2.3f, 0.45f, RGB(255, 255, 230));
    }
    for (float t = -2.2f; t <= 1.5f; t += 0.2f) {                               // body, lit side then shade
        disc_f(cx + ux * t - px * 0.12f, cy + uy * t - py * 0.12f, 0.5f, RGB(235, 235, 240));
        disc_f(cx + ux * t + px * 0.42f, cy + uy * t + py * 0.42f, 0.2f, RGB(150, 150, 165));
    }
    for (float t = 1.5f; t <= 2.7f; t += 0.2f) {                                // red nose cone
        float f = (t - 1.5f) / 1.2f;
        disc_f(cx + ux * t, cy + uy * t, 0.55f * (1.0f - f * f) + 0.05f, RGB(230, 30, 30));
    }
    line_f(cx - ux * 2.2f + px * 0.9f, cy - uy * 2.2f + py * 0.9f, cx - ux * 1.2f, cy - uy * 1.2f, RGB(120, 120, 135));   // tail fins
    line_f(cx - ux * 2.2f - px * 0.9f, cy - uy * 2.2f - py * 0.9f, cx - ux * 1.2f, cy - uy * 1.2f, RGB(120, 120, 135));
}

static void draw_bullet_hd(int sx, int y, int w, uint16_t c) {
    int r, g, b; c_split(c, &r, &g, &b);
    for (int i = 0; i < w * 2; i++) {
        float f = (float)i / (float)(w * 2 - 1 > 0 ? w * 2 - 1 : 1);
        uint16_t core = c_mix(c_mul(c, 14), RGB(255, 255, 255), (int)(f * f * 12.0f), 16);
        hpset(sx * 2 + i, y * 2, core);
        hpset(sx * 2 + i, y * 2 + 1, c_mul(c, 11));
        if (i >= 2 && (i & 1) == 0) { hpset(sx * 2 + i, y * 2 - 1, c_mul(c, 5)); hpset(sx * 2 + i, y * 2 + 2, c_mul(c, 5)); }
    }
    hpset(sx * 2 + w * 2, y * 2, c_mul(c, 8)); hpset(sx * 2 + w * 2, y * 2 + 1, c_mul(c, 8));
}

static void draw_package_hd(int sx, int y) {
    int hx = sx * 2, hy = y * 2;
    hrect(hx, hy, 10, 6, RGB(140, 80, 30));
    for (int i = 0; i < 10; i++) { hpset(hx + i, hy, RGB(190, 130, 70)); hpset(hx + i, hy + 5, RGB(90, 50, 20)); }
    for (int j = 0; j < 6; j++) { hpset(hx, hy + j, RGB(190, 130, 70)); hpset(hx + 9, hy + j, RGB(90, 50, 20)); }
    hrect(hx + 2, hy, 2, 6, RGB(255, 230, 40)); hrect(hx + 6, hy, 2, 6, RGB(255, 230, 40));
    hpset(hx + 2, hy, RGB(255, 250, 200)); hpset(hx + 6, hy, RGB(255, 250, 200));
    hpset(hx + 3, hy + 5, RGB(200, 160, 20)); hpset(hx + 7, hy + 5, RGB(200, 160, 20));
    hpset(hx + 9, hy, RGB(140, 80, 30));
}

static void draw_flak_hd(int sx, int y) {
    bool a = (G.frame & 2) != 0;
    uint16_t core = a ? RGB(255, 255, 255) : RGB(255, 90, 40), mid = a ? RGB(255, 230, 120) : RGB(255, 60, 30), edge = a ? RGB(255, 140, 0) : RGB(170, 30, 20);
    float cx = (float)sx + 1.0f, cy = (float)y + 1.0f;
    disc_f(cx, cy, 1.45f, edge);
    disc_f(cx, cy, 1.05f, mid);
    disc_f(cx, cy, 0.55f, core);
    for (int i = 0; i < 8; i++) {                                               // spikes
        float t = (float)i * 0.7853982f + (a ? 0.0f : 0.39f);
        float r0 = 1.5f, r1 = (i & 1) ? 1.9f : 2.5f;
        line_f(cx + cosf(t) * r0, cy + sinf(t) * r0, cx + cosf(t) * r1, cy + sinf(t) * r1, edge);
    }
}

static void draw_balloon_burner_hd(int sx, int y) {
    float cx = (float)sx + 4.5f, cy = (float)y + 7.9f;
    float f = (float)((G.frame / 3) % 4);
    disc_f(cx, cy - 0.1f, 0.95f + 0.1f * f, RGB(255, 140, 0));
    disc_f(cx, cy, 0.6f + 0.1f * f, RGB(255, 230, 40));
    disc_f(cx, cy + 0.15f, 0.3f, RGB(255, 255, 230));
}

static void draw_launch_pad_hd(int sx, int w) {
    int hx = (sx - 4) * 2, hy = (GROUND_Y - 2) * 2, hw = (w + 8) * 2;
    hrect(hx, hy, hw, 4, RGB(130, 130, 145));
    for (int i = 0; i < hw; i++) {
        hpset(hx + i, hy, RGB(205, 205, 218));
        hpset(hx + i, hy + 3, RGB(70, 70, 82));
        if ((i % 8) == 3) { hpset(hx + i, hy + 1, RGB(80, 80, 95)); hpset(hx + i + 1, hy + 1, RGB(80, 80, 95)); }
    }
    hpset(hx, hy, RGB(150, 150, 165)); hpset(hx + hw - 1, hy, RGB(150, 150, 165)); hpset(hx, hy + 3, RGB(30, 30, 38)); hpset(hx + hw - 1, hy + 3, RGB(30, 30, 38));
    // hazard stripes on the pad edge
    for (int i = 6; i < hw - 6; i++) if (((i >> 2) & 1) == 0) hpset(hx + i, hy + 2, RGB(255, 200, 40));
}

static void draw_ship_hd(int x, int y, int bay) {
    // afterburner: tapering flame trailing from the engine
    int len = 4 + (G.frame & 1) * 2 + ((G.frame >> 1) & 1) * 2;
    for (int k = 0; k < len; k++) {
        int hx = x * 2 - 1 - k;
        uint16_t c = k < 1 ? RGB(255, 250, 200) : k < 3 ? RGB(255, 230, 40) : k < 5 ? RGB(255, 140, 0) : RGB(210, 70, 10);
        if (k < len - 2) { hpset(hx, y * 2 + 6, c); hpset(hx, y * 2 + 7, c); }
        else hpset(hx, y * 2 + 6 + (k & 1), c);
    }
    // bay doors swing down on hinges under the fuselage
    int n = (bay * 3 + BAY_TICKS - 1) / BAY_TICKS;
    if (n > 0) {
        float ex = 0.5f * (float)(n - 1), ey = (float)(n - 1);
        hrect(x * 2 + 15, y * 2 + 12, 6, 1 + n, RGB(20, 18, 26));                 // dark bay opening
        if (n >= 2) hrect(x * 2 + 16, y * 2 + 12, 4, 2, RGB(130, 130, 145));      // the bomb waiting inside
        for (int s = 0; s < 2; s++) {
            float hx0 = s ? (float)x + 10.5f : (float)x + 7.5f, dir = s ? 1.0f : -1.0f;
            line_f(hx0, (float)y + 6.5f, hx0 + dir * ex, (float)y + 6.5f + ey, RGB(255, 140, 0));
            line_f(hx0 + dir * 0.25f, (float)y + 6.5f, hx0 + dir * (ex + 0.25f), (float)y + 6.5f + ey, RGB(200, 90, 0));
        }
    }
}

static void draw_particle_hd(const part_t *p) {
    float px = p->x - G.camx + 0.5f, py = p->y + 0.5f;
    float r = 0.35f + (float)p->life * 0.028f;
    if (p->life > 6) line_f(px, py, px - p->vx * 0.9f, py - p->vy * 0.9f, c_mul(p->col, 9));   // motion streak
    disc_f(px, py, r, p->col);
    if (p->life > 18) disc_f(px, py, r * 0.45f, c_mix(p->col, RGB(255, 255, 255), 10, 16));
}

static void draw_hud_icons_hd(void) {
    // fuel gauge: bevelled trough, gradient bar, tick marks
    int fw = (G.fuel * 50) / FUEL_MAX;
    uint16_t fc = G.fuel > FUEL_MAX / 3 ? RGB(60, 220, 60) : G.fuel > FUEL_MAX / 8 ? RGB(255, 230, 40) : RGB(230, 30, 30);
    for (int i = 0; i < 104; i++) {
        hpset(102 + i, 4, RGB(40, 40, 52)); hpset(102 + i, 13, RGB(110, 110, 125));
        for (int j = 5; j < 13; j++) hpset(102 + i, j, c_mul(RGB(70, 70, 80), 18 - (j - 5)));
    }
    for (int j = 4; j < 14; j++) { hpset(102, j, RGB(40, 40, 52)); hpset(205, j, RGB(110, 110, 125)); }
    if (G.fuel > 0 && (G.fuel > FUEL_MAX / 8 || (G.frame & 8))) {
        for (int i = 0; i < fw * 2; i++)
            for (int j = 6; j < 12; j++) {
                uint16_t c = c_mul(fc, 20 - 2 * (j - 6));
                if (j == 6) c = c_mix(fc, RGB(255, 255, 255), 6, 16);
                hpset(104 + i, j, c);
            }
    }
    for (int k = 1; k < 10; k++) { hpset(104 + k * 10, 11, RGB(10, 10, 30)); hpset(104 + k * 10, 10, RGB(10, 10, 30)); hpset(104 + k * 10 + 1, 11, RGB(10, 10, 30)); }
    // spare ships
    for (int k = 0; k < G.lives && k < 5; k++) {
        int hx = (132 + k * 9) * 2, hy = 4;
        static const char *const ic[] = {
            "...SS.........",
            "...WS.........",
            ".sWWWWWWWWWC..",
            "sWWWWWWWWWWWCC",
            ".sWWWWWWWWWS..",
            "...SsW........",
        };
        for (int j = 0; j < 6; j++) for (int i = 0; ic[j][i]; i++) if (ic[j][i] != '.') hpset(hx + i, hy + j, pal(ic[j][i]));
    }
}

static void draw_ground_hd(const level_t *L, int cam) {
    uint16_t hi = c_mix(L->g1, RGB(255, 255, 255), 3, 16), lo = c_mul(L->g2, 12);
    for (int hx = 0; hx < FB_W; hx++) {
        int wx = hx + cam * 2;                    // world position in framebuffer pixels
        bool top = ((wx >> 3) & 1) != 0;
        uint32_t hz = hash2((uint32_t)wx, 77u);
        uint16_t t1 = top ? L->g1 : L->g2;
        // grass / stubble tufts standing on the horizon
        if ((hz % 5u) == 0) hpset(hx, GROUND_Y * 2 - 1, c_mix(L->g1, L->g2, 1, 3));
        if ((hz % 11u) == 0) hpset(hx, GROUND_Y * 2 - 2, c_mix(L->g1, L->g2, 2, 3));
        hpset(hx, GROUND_Y * 2, hi);
        hpset(hx, GROUND_Y * 2 + 1, L->g1);
        hpset(hx, GROUND_Y * 2 + 2, ((hz >> 8) % 6u) == 0 ? hi : t1);
        hpset(hx, GROUND_Y * 2 + 3, ((hz >> 12) % 7u) == 0 ? L->g1 : t1);
        hpset(hx, GROUND_Y * 2 + 4, ((hz >> 16) % 5u) == 0 ? lo : L->g2);
        hpset(hx, GROUND_Y * 2 + 5, L->g2);
        bool dk = ((wx >> 4) & 1) != 0;
        hpset(hx, GROUND_Y * 2 + 6, dk ? lo : RGB(24, 24, 48));
        hpset(hx, GROUND_Y * 2 + 7, dk ? c_mul(L->g2, 8) : RGB(14, 14, 32));
    }
}

static void draw_stars_hd(int cam) {
    for (int i = 0; i < NSTARS; i++) {
        int x = ((stars[i].x - cam / (4 - stars[i].layer)) % SCR_W + SCR_W) % SCR_W;
        int hx = x * 2 + (int)(hash2((uint32_t)i, 3u) & 1u), hy = stars[i].y * 2 + (int)((hash2((uint32_t)i, 4u) >> 3) & 1u);
        bool twinkle = ((G.frame / 4 + (uint32_t)i * 7u) % 23u) == 0;
        if (stars[i].layer == 3) {
            uint16_t c = RGB(215, 215, 255);
            hpset(hx, hy, c); hpset(hx + 1, hy, c); hpset(hx, hy + 1, c); hpset(hx + 1, hy + 1, c);
            uint16_t g = RGB(70, 70, 120);
            hpset(hx - 1, hy, g); hpset(hx + 2, hy, g); hpset(hx, hy - 1, g); hpset(hx, hy + 2, g);
            hpset(hx + 1, hy - 1, g); hpset(hx + 1, hy + 2, g); hpset(hx - 1, hy + 1, g); hpset(hx + 2, hy + 1, g);
            if (twinkle) { uint16_t w = RGB(255, 255, 255); hpset(hx - 2, hy, g); hpset(hx + 3, hy + 1, g); hpset(hx + 1, hy - 2, g); hpset(hx, hy + 3, g); hpset(hx, hy, w); }
        } else if (stars[i].layer == 2) {
            hpset(hx, hy, RGB(130, 130, 185)); hpset(hx + 1, hy, RGB(70, 70, 110));
        } else {
            hpset(hx, hy, twinkle ? RGB(120, 120, 170) : RGB(60, 60, 100));
        }
    }
}

static void draw_tower(int x, int y, int h, uint16_t tint) {
    if (gfx_scale == 2) { draw_tower_hd(x, y, h, tint); return; }
    uint16_t c1 = tint ? tint : RGB(230, 30, 30), c2 = tint ? tint : RGB(230, 230, 230);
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

static void draw_icbm(int x, int y, int w, int h, uint16_t tint, bool big) {
    if (gfx_scale == 2) { draw_icbm_hd(x, y, w, h, tint, big); return; }
    int cx = x + w / 2;
    int body = big ? 2 : 1;
    for (int j = 0; j < h; j++) {
        int hw = j < 3 ? j / 2 : body;          // nose taper
        uint16_t c;
        if (j < 4) c = RGB(230, 30, 30);
        else if (j % 7 == 3) c = big ? RGB(255, 230, 40) : RGB(40, 90, 255);
        else c = RGB(235, 235, 235);
        if (j >= h - 5) hw = body + 1 + (j - (h - 5)) / 2; // fins
        for (int i = -hw; i <= hw; i++) {
            uint16_t cc = c;
            if (j >= h - 5 && (i == -hw || i == hw)) cc = RGB(130, 130, 145);
            pset(cx + i, y + j, tint ? tint : cc);
        }
    }
}

// Bomb: rounded body, orange nose band, finned tail. Leaves the bay lying flat (nose
// forward) and swings nose-down over its first ~0.7 s of fall.
static void draw_bomb(int cx, int cy, int age) {
    if (gfx_scale == 2) { draw_bomb_hd(cx, cy, age); return; }
    float a = age / 22.0f; if (a > 1) a = 1;
    float dx = 1.0f - a, dy = a, n = __builtin_sqrtf(dx * dx + dy * dy);
    float c = dx / n, s = dy / n;                     // nose direction
    for (int py = -5; py <= 5; py++)
        for (int px = -5; px <= 5; px++) {
            float lx = px * c + py * s, ly = -px * s + py * c;   // along / across the bomb
            float al = ly < 0 ? -ly : ly;
            uint16_t col = 0;
            if (lx >= -1.5f && lx <= 2.5f && al <= (lx > 1.5f ? 0.6f : 1.2f))
                col = lx > 1.0f ? RGB(255, 140, 0) : RGB(170, 170, 185);   // nose / body
            else if (lx >= -2.5f && lx < -1.5f && al <= 0.5f) col = RGB(130, 130, 145);   // tail stem
            else if (lx >= -3.5f && lx < -2.5f && al <= 1.6f) col = RGB(255, 140, 0);    // fins
            if (col) pset(cx + px, cy + py, col);
        }
}

// Ground blast: flickering flames whose height dies away as it burns out.
static void draw_fire(const ent_t *e, int sx) {
    if (gfx_scale == 2) { draw_fire_hd(e, sx); return; }
    float k = (float)e->t / FIRE_TICKS;
    for (int i = 0; i < e->w; i++) {
        uint32_t h32 = (uint32_t)(i * 2654435761u) ^ (G.frame * 40503u) ^ ((uint32_t)e->state << 20);
        h32 ^= h32 >> 13;
        int edge = i < 3 ? i : e->w - 1 - i < 3 ? e->w - 1 - i : 3;     // lower at the ends
        int h = (int)((FIRE_H - 3 + (int)(h32 % 4)) * k * (0.55f + 0.15f * edge));
        for (int j = 0; j < h; j++) {
            int y = GROUND_Y - 1 - j;
            uint16_t col = j < h / 3 ? RGB(255, 255, 255) : j < (2 * h) / 3 ? RGB(255, 230, 40) : RGB(255, 140, 0);
            if (k < 0.4f && j >= h / 3) col = RGB(230, 30, 30);       // dying embers
            pset(sx + i, y, col);
        }
    }
}

static void draw_entity(const ent_t *e) {
    int sx = (int)(ent_sx(e) + 0.5f), y = (int)(e->y + 0.5f);
    uint16_t tint = e->flash ? RGB(255, 255, 255) : 0;
    switch (e->type) {
    case E_TREE: draw_sprite(&SPR_TREE, sx, y, false, tint); break;
    case E_HOUSE: draw_sprite(&SPR_HOUSE, sx, y, false, tint); break;
    case E_CACTUS: draw_sprite(&SPR_CACTUS, sx, y, false, tint); break;
    case E_TOWER: draw_tower(sx, y, e->h, tint); break;
    case E_RADAR: draw_sprite(((G.frame / 20) & 1) ? &SPR_RADAR2 : &SPR_RADAR1, sx, y, false, tint); break;
    case E_HQ: draw_sprite(&SPR_HQ, sx, y, false, tint); break;
    case E_ICBM: draw_icbm(sx, y, e->w, e->h, tint, false); break;
    case E_BIGICBM:
        draw_icbm(sx, y, e->w, e->h, tint, true);
        if (gfx_scale == 2) { draw_launch_pad_hd(sx, e->w); break; }
        fill_rect(sx - 4, GROUND_Y - 2, e->w + 8, 2, RGB(130, 130, 145));
        break;
    case E_TANK: draw_sprite(G.level == 3 ? &SPR_MTANK : &SPR_TANK, sx, y, false, tint); break;
    case E_MINITANK: draw_sprite(&SPR_MINITANK, sx, y, false, tint); break;
    case E_JET: draw_sprite(&SPR_JET, sx, y, false, tint); break;
    case E_BOMBER: draw_sprite(&SPR_BOMBER, sx, y, false, tint); break;
    case E_BALLOON:
        draw_sprite(&SPR_BALLOON, sx, y, false, tint);
        if (gfx_scale == 2) { if ((G.frame / 3) & 1) draw_balloon_burner_hd(sx, y); break; }
        if ((G.frame / 3) & 1) pset(sx + 4, y + 7, RGB(255, 230, 40));   // burner flicker
        break;
    case E_GMISSILE: {
        // a short body along its heading, flame behind while it has fuel
        if (gfx_scale == 2) { draw_missile_hd(e, sx, y); break; }
        float vl = sqrtf(e->vx * e->vx + e->vy * e->vy) + 0.001f, ux = e->vx / vl, uy = e->vy / vl;
        for (int k = 0; k < 5; k++) pset(sx + 1 + (int)(ux * (k - 2)), y + 1 + (int)(uy * (k - 2)), k == 4 ? RGB(230, 30, 30) : RGB(230, 230, 230));
        if (e->t > 0) pset(sx + 1 - (int)(ux * 4), y + 1 - (int)(uy * 4), (G.frame & 1) ? RGB(255, 230, 40) : RGB(255, 140, 0));
        break;
    }
    case E_MOTHER: draw_sprite(&SPR_MOTHER, sx, y, false, tint); break;
    case E_CRATE: draw_sprite(&SPR_CRATE, sx, y, false, tint); break;
    case E_PBULLET: if (gfx_scale == 2) { draw_bullet_hd(sx, y, e->w, RGB(255, 230, 40)); break; } fill_rect(sx, y, e->w, 1, RGB(255, 230, 40)); break;
    case E_EBULLET: if (gfx_scale == 2) { draw_bullet_hd(sx, y, e->w, RGB(255, 60, 200)); break; } fill_rect(sx, y, e->w, 1, RGB(255, 60, 200)); break;
    case E_BOMB:
        if (e->state == 1) {   // falling supply package
            if (gfx_scale == 2) { draw_package_hd(sx, y); break; }
            fill_rect(sx, y, 5, 3, RGB(140, 80, 30));
            pset(sx + 1, y + 1, RGB(255, 230, 40)); pset(sx + 3, y + 1, RGB(255, 230, 40));
            break;
        }
        draw_bomb(sx + e->w / 2, y + e->h / 2, e->t);
        break;
    case E_FIRE: draw_fire(e, sx); break;
    case E_FLAK:
        if (gfx_scale == 2) { draw_flak_hd(sx, y); break; }
        fill_rect(sx, y, 2, 2, (G.frame & 2) ? RGB(255, 255, 255) : RGB(255, 60, 30));
        break;
    }
}

static void draw_ship(int x, int y, int bay) {
    draw_sprite(&SPR_SHIP, x, y, false, 0);
    if (gfx_scale == 2) { draw_ship_hd(x, y, bay); return; }
    // flame flicker
    pset(x - 1, y + 3, (G.frame & 2) ? RGB(255, 230, 40) : RGB(255, 140, 0));
    if (G.frame & 1) pset(x - 2, y + 3, RGB(255, 140, 0));
    // bay doors swing down as they open
    int n = (bay * 3 + BAY_TICKS - 1) / BAY_TICKS;
    for (int i = 0; i < n; i++) {
        pset(x + 7 - i / 2, y + 6 + i, RGB(255, 140, 0));
        pset(x + 10 + i / 2, y + 6 + i, RGB(255, 140, 0));
    }
}

static void draw_shield(int x, int y) {
    if (gfx_scale == 2) { draw_shield_hd(x, y); return; }
    // ellipse around the ship
    int cx = x + SHIP_W / 2, cy = y + 3, rx = 13, ry = 7;
    uint16_t c = (G.shield > 8 || (G.frame & 2)) ? RGB(60, 230, 255) : RGB(40, 90, 255);
    for (int i = -rx; i <= rx; i++) {
        int t = (rx * rx - i * i) * ry * ry;  // (dy)^2 * rx^2
        int dy = 0;
        while ((dy + 1) * (dy + 1) * rx * rx <= t) dy++;
        if (((i + (int)G.frame) & 3) == 0) continue;  // shimmer
        pset(cx + i, cy - dy, c);
        pset(cx + i, cy + dy, c);
    }
}

static void draw_hud(void) {
    char buf[24];
    fill_rect(0, 0, SCR_W, HUD_H - 1, RGB(10, 10, 30));
    if (gfx_scale == 2) { for (int i = 0; i < FB_W; i++) hpset(i, 2 * (HUD_H - 1) - 1, RGB(30, 30, 70)); }
    snprintf(buf, sizeof buf, "%06lu", (unsigned long)G.score);
    draw_text(1, 1, buf, RGB(255, 255, 255), 1);
    // fuel gauge
    draw_text(44, 1, "F", RGB(60, 220, 60), 1);
    int fw = (G.fuel * 50) / FUEL_MAX;
    uint16_t fc = G.fuel > FUEL_MAX / 3 ? RGB(60, 220, 60) : G.fuel > FUEL_MAX / 8 ? RGB(255, 230, 40) : RGB(230, 30, 30);
    if (gfx_scale == 2) draw_hud_icons_hd();
    else {
    fill_rect(51, 2, 52, 5, RGB(70, 70, 80));
    if (G.fuel > 0 && (G.fuel > FUEL_MAX / 8 || (G.frame & 8))) fill_rect(52, 3, fw, 3, fc);
    // shield marker at 10% steps
    for (int k = 1; k < 10; k++) pset(52 + k * 5, 6, RGB(10, 10, 30));
    }
    // bombs
    snprintf(buf, sizeof buf, "B%02d", G.bombs);
    draw_text(108, 1, buf, G.bombs ? RGB(255, 140, 0) : RGB(230, 30, 30), 1);
    // lives
    for (int k = 0; k < G.lives && k < 5 && gfx_scale == 1; k++) {
        int x = 132 + k * 9;
        fill_rect(x, 3, 7, 2, RGB(255, 255, 255));
        pset(x + 1, 2, RGB(255, 255, 255)); pset(x + 7, 4, RGB(60, 230, 255));
    }
    snprintf(buf, sizeof buf, "HI%06lu", (unsigned long)G.hiscore);
    draw_text(SCR_W - text_w(buf, 1) - 1, 1, buf, RGB(170, 60, 255), 1);
}

static void draw_ground(void) {
    const level_t *L = (G.state == GS_TITLE || G.state >= GS_LOGO) ? &LEVELS[0] : LV();
    int cam = (int)G.camx;
    if (gfx_scale == 2) { draw_ground_hd(L, cam); return; }
    for (int x = 0; x < SCR_W; x++) {
        int wx = x + cam;
        uint16_t top = ((wx >> 2) & 1) ? L->g1 : L->g2;
        pset(x, GROUND_Y, L->g1);
        pset(x, GROUND_Y + 1, top);
        pset(x, GROUND_Y + 2, L->g2);
        pset(x, GROUND_Y + 3, ((wx >> 3) & 1) ? L->g2 : RGB(20, 20, 40));
    }
}

static void draw_stars(float spd_scale) {
    int cam = (int)(G.camx * spd_scale);
    if (gfx_scale == 2) { draw_stars_hd(cam); return; }
    for (int i = 0; i < NSTARS; i++) {
        int x = ((stars[i].x - cam / (4 - stars[i].layer)) % SCR_W + SCR_W) % SCR_W;
        uint16_t c = stars[i].layer == 3 ? RGB(200, 200, 255) : stars[i].layer == 2 ? RGB(110, 110, 160) : RGB(60, 60, 100);
        pset(x, stars[i].y, c);
    }
}

// "SKY STRIKE" at 3x, rendered from the 1x font so it can be squeezed: the logo turns
// about its vertical axis (width = cos) while it zooms in, settling at tick `spin`.
static void draw_logo(int t) {
    static const char *const LOGO = "SKY STRIKE";
    const int lw = text_w(LOGO, 1);
    float k = t >= LOGO_SPIN ? 1.0f : (float)t / LOGO_SPIN;
    float ease = 1.0f - (1.0f - k) * (1.0f - k) * (1.0f - k);
    float ang = (1.0f - ease) * 3.0f * 6.2831853f;          // three turns, slowing to a stop
    // cos via a parabola-corrected approximation (no libm needed)
    float a = ang; while (a > 3.1415927f) a -= 6.2831853f;
    float x = a < 0 ? -a : a;                                // |a| in [0, pi]
    float c = 1.0f - 2.0f * x / 3.1415927f;                  // rough cos
    c = c * (1.5f - 0.5f * c * c);                           // smooth the corners
    float zoom = 0.25f + 0.75f * ease;
    float sx = 3.0f * zoom * c, sy = 3.0f * zoom;
    if (sx > -0.06f && sx < 0.06f) return;                    // edge-on
    int cx = SCR_W / 2, top = 17 + (int)((1.0f - zoom) * 10);
    int hw = (int)(lw * (sx < 0 ? -sx : sx) / 2) + 1, hh = (int)(7 * sy);
    bool back = sx < 0;
    // sampled at framebuffer resolution: at scale 2 the smoothed font shows through
    int g = gfx_scale;
    for (int layer = 0; layer < 2; layer++) {               // orange shadow, then yellow face
        uint16_t col = layer ? (back ? RGB(200, 120, 20) : RGB(255, 230, 40)) : RGB(255, 140, 0);
        int oy = layer ? 0 : g;
        for (int y = 0; y < hh * g; y++) {
            float v = y / (sy * g);
            for (int dx = -hw * g; dx <= hw * g; dx++) {
                float u = dx / (sx * g) + lw / 2.0f;
                if (u < 0 || u >= lw || v >= 7) continue;
                if (text_pixel(LOGO, u, v)) hpset(cx * g + dx, top * g + y + oy, col);
            }
        }
    }
}

static void draw_points_row(int x, int y, int icon, const char *name, const char *pts) {
    switch (icon) {
    case E_HOUSE: draw_sprite(&SPR_HOUSE, x, y, false, 0); break;
    case E_TOWER: draw_tower(x + 3, y - 3, 12, 0); break;
    case E_ICBM: draw_icbm(x + 3, y - 3, 7, 12, 0, false); break;
    case E_MINITANK: draw_sprite(&SPR_MINITANK, x + 1, y + 2, false, 0); break;
    case E_JET: draw_sprite(&SPR_JET, x, y + 2, false, 0); break;
    case E_BOMBER: draw_sprite(&SPR_BOMBER, x - 4, y + 2, false, 0); break;
    case E_BALLOON: draw_sprite(&SPR_BALLOON, x + 5, y - 2, false, 0); break;
    case E_CRATE: draw_sprite(&SPR_CRATE, x + 2, y - 3, false, 0); break;
    case E_RADAR: draw_sprite(&SPR_RADAR1, x + 1, y - 3, false, 0); break;
    }
    draw_text(x + 22, y + 1, name, RGB(200, 200, 220), 1);
    draw_text(x + 112 - text_w(pts, 1), y + 1, pts, RGB(255, 230, 40), 1);
}

static void draw_attract(void) {
    char buf[40];
    switch (G.state) {
    case GS_LOGO: {
        int t = LOGO_TICKS - G.timer;
        draw_logo(t);
        if (t > LOGO_SPIN + 10) {
            int n = (int)(sizeof CREDITS / sizeof CREDITS[0]);
            for (int i = 0; i < n; i++)
                if (t > LOGO_SPIN + 10 + i * 20)
                    draw_text_c(58 + i * 16, CREDITS[i], i == n - 1 ? RGB(170, 60, 255) : RGB(255, 255, 255), 1);
        }
        int sx = (int)((t * 3) % 300) - 30;
        draw_ship(sx, 106, 0);
        break;
    }
    case GS_SCORES:
        draw_text_c(14, "HIGH SCORES", RGB(255, 230, 40), 2);
        for (int i = 0; i < NHS; i++) {
            int y = 40 + i * 15;
            uint16_t c = i == 0 ? RGB(255, 230, 40) : RGB(255, 255, 255);
            snprintf(buf, sizeof buf, "%d.", i + 1);
            draw_text(40, y, buf, RGB(170, 60, 255), 1);
            snprintf(buf, sizeof buf, "%06lu", (unsigned long)hs[i].score);
            draw_text(64, y, buf, c, 1);
            if (hs[i].loop) snprintf(buf, sizeof buf, "WAVE %d MISSION %d", hs[i].loop + 1, hs[i].level + 1);
            else snprintf(buf, sizeof buf, "MISSION %d", hs[i].level + 1);
            draw_text(116, y, buf, RGB(60, 230, 255), 1);
        }
        break;
    case GS_POINTS:
        draw_text_c(3, "SCORE TABLE", RGB(255, 230, 40), 2);
        draw_points_row(4,   23, E_HOUSE,    "HOUSE",     "30");
        draw_points_row(4,   37, E_TOWER,    "TOWER",     "50");
        draw_points_row(4,   51, E_ICBM,     "MISSILE",   "100");
        draw_points_row(4,   65, E_MINITANK, "TANK",      "200");
        draw_points_row(124, 23, E_JET,      "JET",       "100");
        draw_points_row(124, 37, E_BOMBER,   "BOMBER",    "150");
        draw_points_row(124, 51, E_BALLOON,  "BALLOON",   "20");
        draw_points_row(124, 65, E_CRATE,    "CRATE",     "50");
        draw_text_c(83, "MISSILE SHOT IN FLIGHT  150", RGB(200, 200, 220), 1);
        draw_text_c(96, "MISSION TARGET  1000 X MISSION", RGB(255, 140, 0), 1);
        draw_text_c(109, "FUEL LEFT / 10 = BONUS", RGB(60, 220, 60), 1);
        break;
    }
}

static void sky_render(uint16_t *fb) {
    FB = fb;
    // sky
    fill_gradient_v(0, GROUND_Y, RGB(0, 0, 0), RGB(0, 0, 40));
    fill_rect(0, GROUND_Y, SCR_W, SCR_H - GROUND_Y, 0);
    draw_stars(1.0f);
    draw_ground();

    char buf[32];
    if (G.state == GS_TITLE) {
        draw_logo(LOGO_SPIN);
        snprintf(buf, sizeof buf, "< MISSION %d >", G.title_sel + 1);
        draw_text_c(62, buf, RGB(255, 255, 255), 1);
        draw_text_c(74, LEVELS[G.title_sel].goal, RGB(170, 60, 255), 1);
        int sx = (int)(G.frame % 300) - 30;
        draw_ship(sx, 112 - 5 - (int)((G.frame / 8) % 2), false);
        snprintf(buf, sizeof buf, "HI %06lu", (unsigned long)G.hiscore);
        draw_text_c(127, buf, RGB(170, 60, 255), 1);
        return;
    }

    if (G.state >= GS_LOGO) { draw_attract(); return; }

    for (int pass = 0; pass < 3; pass++)
        for (int i = 0; i < MAX_ENT; i++) {
            const ent_t *e = &ents[i];
            if (e->type == E_NONE || !e->world) continue;
            int want = e->type == E_FIRE ? 2 : (e->type == E_TANK || e->type == E_MINITANK) ? 1 : 0;
            if (want == pass) draw_entity(e);
        }
    for (int i = 0; i < MAX_ENT; i++)
        if (ents[i].type != E_NONE && !ents[i].world) draw_entity(&ents[i]);

    for (int i = 0; i < MAX_PART; i++)
        if (parts[i].life) {
            if (gfx_scale == 2) draw_particle_hd(&parts[i]);
            else pset((int)(parts[i].x - G.camx), (int)parts[i].y, parts[i].col);
        }

    if (G.alive && G.state != GS_OVER) {
        bool blink = G.invuln > 0 && (G.frame & 2);
        if (!blink) draw_ship((int)G.px, (int)G.py, G.bay);
        if (G.shield > 0) draw_shield((int)G.px, (int)G.py);
    }

    // off-screen tank pointer
    for (int i = 0; i < MAX_ENT; i++) {
        const ent_t *e = &ents[i];
        if (e->type == E_TANK && e->x - G.camx > SCR_W - 4 && (G.frame & 8)) {
            draw_text(SCR_W - 34, GROUND_Y - 12, "TANK>", RGB(230, 30, 30), 1);
        }
    }

    // bomb-bay line marker on the left edge
    if (gfx_scale == 2) {
        for (int j = 0; j < 6; j++) {
            hpset(0, BOMB_LINE * 2 + j, RGB(255, 170, 30)); hpset(1, BOMB_LINE * 2 + j, RGB(255, 140, 0));
            if (j > 0 && j < 5) hpset(2, BOMB_LINE * 2 + j, RGB(200, 90, 0));
        }
    } else
    for (int y = BOMB_LINE; y < BOMB_LINE + 3; y++) pset(0, y, RGB(255, 140, 0));

    draw_hud();
    snprintf(buf, sizeof buf, "MISSION %d: %s", G.level + 1, LV()->goal);
    draw_text_c(127, buf, RGB(170, 60, 255), 1);

    switch (G.state) {
    case GS_INTRO:
        snprintf(buf, sizeof buf, "MISSION %d", G.level + 1);
        draw_text_c(40, buf, RGB(255, 230, 40), 2);
        draw_text_c(62, LV()->goal, RGB(255, 255, 255), 1);
        if (G.loop) { snprintf(buf, sizeof buf, "WAVE %d", G.loop + 1); draw_text_c(74, buf, RGB(230, 30, 30), 1); }
        break;
    case GS_CLEAR:
        draw_text_c(44, "MISSION COMPLETE", RGB(60, 220, 60), 2);
        snprintf(buf, sizeof buf, "FUEL BONUS %d", G.fuel / 10);
        draw_text_c(66, buf, RGB(255, 255, 255), 1);
        break;
    case GS_OVER:
        draw_text_c(50, "GAME OVER", RGB(230, 30, 30), 3);
        break;
    case GS_WIN:
        draw_text_c(40, "ALL TARGETS", RGB(255, 230, 40), 2);
        draw_text_c(60, "DESTROYED!", RGB(255, 230, 40), 2);
        draw_text_c(84, "NEXT WAVE IS FASTER", RGB(255, 255, 255), 1);
        break;
    default:
        break;
    }
}

#ifdef GAME_TEST
// test hooks for the host harness only
void game_test_god(void) { if (G.state == GS_PLAY) { G.invuln = 5; G.lives = 3; } }
int game_test_level(void) { return G.level; }
int game_test_state(void) { return G.state; }
#endif
#ifdef GAME_TEST
float game_test_tank_sx(void) {
    for (int i = 0; i < MAX_ENT; i++) if (ents[i].type == E_TANK) return ents[i].x - G.camx;
    return -999;
}
float game_test_px(void) { return G.px; }
int game_test_count(int type) { int n = 0; for (int i = 0; i < MAX_ENT; i++) n += ents[i].type == type; return n; }
int game_test_type(const char *name) { return !strcmp(name, "balloon") ? E_BALLOON : !strcmp(name, "bomber") ? E_BOMBER : !strcmp(name, "gm") ? E_GMISSILE : !strcmp(name, "mother") ? E_MOTHER : !strcmp(name, "crate") ? E_CRATE : !strcmp(name, "fire") ? E_FIRE : 0; }
float game_test_py(void) { return G.py; }
#endif

// 24 ticks a second: the whole game at 80% of the speed it is tuned for (user, 2026-12-18)
ARCADE_GAME_HZ(sky, 24, 10, "SKY STRIKE", "BOMB AND SHOOT 5 MISSIONS", sky_init, sky_step, sky_render, NULL, SKY_TUNES)
