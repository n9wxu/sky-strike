// Shared by the files of src/sky; the platform sees only game.h.
#pragma once
#include "game.h"
#include "gfx.h"
#include "tuning.h"

// colours
#define C_WHITE  RGB(255, 255, 255)
#define C_RED    RGB(230, 30, 30)
#define C_ORANGE RGB(255, 140, 0)
#define C_YELLOW RGB(255, 230, 40)
#define C_GREEN  RGB(60, 220, 60)
#define C_CYAN   RGB(60, 230, 255)
#define C_BLUE   RGB(40, 90, 255)
#define C_PURPLE RGB(170, 60, 255)
#define C_STEEL  RGB(130, 130, 145)
#define C_SMOKE  RGB(200, 200, 200)
#define C_NIGHT  RGB(10, 10, 30)

// the world
enum {
    E_NONE,
    E_TREE, E_HOUSE, E_TOWER, E_CACTUS, E_RADAR, E_ICBM, E_BIGICBM, E_HQ, E_TANK, E_MINITANK,
    E_ICBM_UP,
    E_JET, E_BOMBER, E_BALLOON, E_MOTHER, E_CRATE,
    E_PBULLET, E_BOMB, E_PACKAGE, E_FLAK, E_EBULLET, E_FIRE, E_GMISSILE,
    E_COUNT
};

typedef struct {
    uint8_t type;
    bool world;     // x scrolls with the ground
    bool target;    // destroying it completes the mission
    float x, y, vx, vy;
    int16_t w, h, hp, t, state, flash;
    uint8_t burnt;  // fire_id of the last fire that hit it
    uint8_t aux;    // bomber: returns so far
} ent_t;

enum {
    K_GROUND    = 1 << 0,
    K_TOUGH     = 1 << 1,   // bombs are duds, fire slides past
    K_SHOOTABLE = 1 << 2,
    K_THREAT    = 1 << 3,   // the shield rams it
    K_SPENT     = 1 << 4,   // used up by hitting the ship
    K_NOHIT     = 1 << 5,
    K_BOMB      = 1 << 6,
    K_WORTH     = 1 << 7,   // worth a bomb
};
typedef struct {
    uint16_t flags;
    const sprite_t *spr;                // size: the sprite's, or w x h
    int8_t w, h;
    int8_t hp;                          // 0: 1
    int16_t pts;
    int16_t ram_pts;
    void (*update)(ent_t *e);
    void (*spawned)(ent_t *e);          // placed as scenery
} kind_t;
extern const kind_t KINDS[E_COUNT];
static inline bool has(const ent_t *e, int flags) { return (KINDS[e->type].flags & flags) != 0; }

#define MAX_ENT 110
#define MAX_PART 140
#define MAX_BLAST 8
#define BLAST_TICKS_PER_FRAME 2
#define NSTARS 36
typedef struct { float x, y, vx, vy; uint8_t life; uint16_t col; } part_t;
typedef struct { int16_t x, y; uint8_t layer; } star_t;
typedef struct { float x, y; uint8_t ticks; bool big; } blast_t;   // a fireball, for the art only; x in the world

// missions
typedef struct { uint8_t upto, type; } scenery_t;   // roll 0..99 < upto; the last has upto 100
typedef struct {
    const char *goal;
    uint16_t g1, g2;
    const scenery_t *scenery;
    bool jets, jets_shoot, bombers, icbms;
    uint8_t target;
    int target_dist;          // world px
    float tank_speed;
    bool missile_tank;
    bool tank_dodges;
} level_t;
#define NLEVELS 5
extern const level_t LEVELS[NLEVELS];

// the game in progress
enum { GS_TITLE, GS_INTRO, GS_PLAY, GS_CLEAR, GS_OVER, GS_WIN, GS_LOGO, GS_SCORES, GS_POINTS, GS_COUNT };

typedef struct {
    int state, timer, level, loop;
    uint32_t score, hiscore;
    int lives, fuel, bombs;
    float camx, speed, thr;       // thr: 0 cruise .. 1 full
    float px, py, pvy, pvx;
    int bay;                      // 0 shut .. BAY_TICKS open
    bool alive;
    int respawn, invuln, shield, cooldown;
    int t_mother, t_jet, t_bomber;
    float next_ground;
    bool target_up;
    float target_due;             // camx
    int title_sel;
    bool demo;
    int demo_t, idle;
    input_t prev;
    uint32_t frame;
    uint8_t fire_id;
    ent_t ents[MAX_ENT];
    part_t parts[MAX_PART];
    blast_t blasts[MAX_BLAST];
    star_t stars[NSTARS];
} sky_state_t;
extern sky_state_t sky_state;
#define G sky_state

static inline const level_t *LV(void) { return &LEVELS[G.level]; }
static inline float diff(void) { return 1.0f + WAVE_HARDER * (float)G.loop; }

// entities.c
ent_t *spawn(int type, bool world, float x, float y, int w, int h);
ent_t *spawn_kind(int type, bool world, float x, float y);
ent_t *spawn_on_ground(int type, float wx);
void clear_world(void);
void update_entities(void);
int count_type(int type);
float ent_sx(const ent_t *e);
bool overlap(float ax, float ay, int aw, int ah, float bx, float by, int bw, int bh);
bool damage(ent_t *e);          // true: destroyed
void boom(const ent_t *e);
void ground_fire(float wx_center, float vx);

// collide.c
void collisions(void);

// player.c
void ship_place(float y);
void ship_refit(void);
void ship_control(const input_t *in);
void ship_victory_run(void);
void ship_respawn_tick(void);
void kill_player(void);
void add_score(int pts);

// levels.c
void new_game(int lvl);
void start_level(int lvl);
void scroll_scenery(bool targets);
void spawn_mission(void);
void target_destroyed(ent_t *e);
const sprite_t *tank_sprite(void);

// attract.c
typedef struct { uint32_t score; uint8_t level, loop; } hs_t;
#define NHS 5
extern const hs_t *const high_scores;
void hs_insert(void);
void to_title(void);
void demo_start(int lvl);
void demo_next(void);
void attract_page(int st, int ticks);
void demo_pilot(input_t *in);

// fx.c
void explode(float sx, float y, uint16_t c1, uint16_t c2, int n, float force);
void update_fx(void);
int blast_ticks(bool big);
void init_stars(void);

// sound.c
void sky_sfx(int id);           // silent in the attract mode
void sound_quiet(bool q);
void sound_engine(void);
void sound_engine_off(void);
void sound_music(void);

// sky.c, render.c
bool attract_screen(void);
bool attract_mode(void);        // an attract page, or the demo flying
void screen_draw(void);
