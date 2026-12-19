#include "draw.h"
#include "music.h"
#include <string.h>

sky_state_t sky_state;

typedef struct {
    const input_t *in;      // in the demo: the autopilot's
    const input_t *raw;
    bool a, start;          // pressed this tick
    bool any;               // anything held on raw
} tick_t;

enum { GO_ON, STOP, LEAVE_FOR_MENU };

static void remember_buttons(const input_t *in) { G.prev.a = in->a; G.prev.b = in->b; G.prev.start = in->start; }

static int step_title(const tick_t *t) {
    const input_t *in = t->in;
    if (in->up && !G.prev.up && G.title_sel > 0) G.title_sel--;
    if (in->down && !G.prev.down && G.title_sel < NLEVELS - 1) G.title_sel++;
    if (t->a || t->start) { rng_s ^= G.frame * 2654435761u; new_game(G.title_sel); }
    if (in->b && !G.prev.b) { G.prev.b = true; return LEAVE_FOR_MENU; }
    if (t->any) G.idle = 0;
    else if (++G.idle >= TITLE_IDLE) demo_start(0);
    return GO_ON;
}

static int step_intro(const tick_t *t) {
    if (--G.timer <= 0 || t->a) { G.state = GS_PLAY; remember_buttons(t->in); return STOP; }
    return GO_ON;
}

static bool demo_mission_over(void) { return ++G.demo_t >= DEMO_TICKS || (!G.alive && G.respawn < 30); }

static int step_play(const tick_t *t) {
    ship_control(t->in);
    G.camx += G.speed;
    if (G.invuln > 0) G.invuln--;
    if (G.shield > 0) G.shield--;
    scroll_scenery(true);
    spawn_mission();
    update_entities();
    if (G.state != GS_PLAY) return GO_ON;
    collisions();
    if (G.demo && demo_mission_over()) { demo_next(); return GO_ON; }
    ship_respawn_tick();
    return GO_ON;
}

static int step_clear(const tick_t *t) {
    G.speed += (SPEED_FAST * 1.5f - G.speed) * 0.05f;
    G.camx += G.speed;
    scroll_scenery(false);
    update_entities();
    ship_victory_run();
    if (--G.timer <= 0) {
        add_score(G.fuel / FUEL_BONUS);
        if (G.demo) demo_next();
        else if (G.level == NLEVELS - 1) { G.state = GS_WIN; G.timer = WIN_TICKS; }
        else start_level(G.level + 1);
    }
    return GO_ON;
}

static int step_over(const tick_t *t) {
    if (--G.timer <= 0 || (G.timer < OVER_SKIP && (t->a || t->start))) to_title();
    return GO_ON;
}

static int step_win(const tick_t *t) {
    if (--G.timer <= 0) { G.loop++; G.lives++; start_level(0); }
    return GO_ON;
}

static int step_logo(const tick_t *t) { if (--G.timer <= 0) attract_page(GS_SCORES, SCORES_TICKS); return GO_ON; }
static int step_scores(const tick_t *t) { if (--G.timer <= 0) attract_page(GS_POINTS, POINTS_TICKS); return GO_ON; }
static int step_points(const tick_t *t) { if (--G.timer <= 0) to_title(); return GO_ON; }

typedef struct {
    int (*step)(const tick_t *t);
    void (*draw)(void);
    float drift;                        // camx per tick; 0: the step scrolls
    bool attract;
} screen_t;
static const screen_t SCREENS[GS_COUNT] = {
    [GS_TITLE]  = {.step = step_title,  .draw = draw_title,       .drift = 1.0f},
    [GS_INTRO]  = {.step = step_intro,  .draw = draw_intro,       .drift = 1.0f},
    [GS_PLAY]   = {.step = step_play,   .draw = draw_play},
    [GS_CLEAR]  = {.step = step_clear,  .draw = draw_clear},
    [GS_OVER]   = {.step = step_over,   .draw = draw_over,        .drift = 0.6f},
    [GS_WIN]    = {.step = step_win,    .draw = draw_win,         .drift = 1.0f},
    [GS_LOGO]   = {.step = step_logo,   .draw = draw_logo_page,   .drift = 1.0f, .attract = true},
    [GS_SCORES] = {.step = step_scores, .draw = draw_scores_page, .drift = 1.0f, .attract = true},
    [GS_POINTS] = {.step = step_points, .draw = draw_points_page, .drift = 1.0f, .attract = true},
};

bool attract_screen(void) { return SCREENS[G.state].attract; }
bool attract_mode(void) { return G.demo || attract_screen(); }
void screen_draw(void) { SCREENS[G.state].draw(); }

static void sky_init(uint32_t seed) {
    memset(&G, 0, sizeof G);
    G.hiscore = high_scores[0].score;
    rng_s = seed ? seed : 0x12345678u;
    init_stars();
    G.state = GS_TITLE;
    G.speed = SPEED_SLOW;
    ship_place(60);
}

static bool any_press(const input_t *in) {
    return (in->a && !G.prev.a) || (in->b && !G.prev.b) || (in->start && !G.prev.start);
}

static bool sky_tick(const input_t *raw) {
    G.frame++;
    bool any = raw->a || raw->b || raw->start || raw->up || raw->down || raw->left || raw->right;
    if (attract_mode() && any_press(raw)) {
        to_title();
        remember_buttons(raw);
        sound_engine_off();
        return false;
    }
    sound_quiet(attract_mode());
    input_t pilot;
    const input_t *in = raw;
    if (G.demo) { demo_pilot(&pilot); in = &pilot; }
    tick_t t = {in, raw, in->a && !G.prev.a, in->start && !G.prev.start, any};

    const screen_t *s = &SCREENS[G.state];
    if (s->drift) G.camx += s->drift;
    int next = s->step(&t);
    if (next == LEAVE_FOR_MENU) return true;
    if (next == STOP) return false;
    sound_engine();
    update_fx();
    G.prev = G.demo ? *raw : *in;
    return false;
}

static bool sky_step(const input_t *in) {
    bool menu = sky_tick(in);
    sound_music(menu);
    return menu;
}

#ifdef GAME_TEST
void game_test_god(void) { if (G.state == GS_PLAY) { G.invuln = 5; G.lives = 3; } }
int game_test_level(void) { return G.level; }
int game_test_state(void) { return G.state; }
float game_test_tank_sx(void) {
    for (int i = 0; i < MAX_ENT; i++) if (G.ents[i].type == E_TANK) return G.ents[i].x - G.camx;
    return -999;
}
float game_test_px(void) { return G.px; }
float game_test_py(void) { return G.py; }
int game_test_count(int type) { return count_type(type); }
int game_test_type(const char *name) {
    static const struct { const char *name; int type; } T[] = {
        {"balloon", E_BALLOON}, {"bomber", E_BOMBER}, {"gm", E_GMISSILE}, {"mother", E_MOTHER}, {"crate", E_CRATE}, {"fire", E_FIRE},
    };
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) if (!strcmp(name, T[i].name)) return T[i].type;
    return 0;
}
#endif

// tuned at GAME_FPS; 24 a second plays it at 80%
ARCADE_GAME_HZ(sky, 24, 10, "SKY STRIKE", "BOMB AND SHOOT 5 MISSIONS", sky_init, sky_step, sky_render, NULL, SKY_TUNES)
