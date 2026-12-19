#include "draw.h"
#include <stdio.h>

#define C_TEXT   RGB(200, 200, 220)

static const char *const CREDITS[] = {
    "DESIGNED BY JOE JULICHER",
    "PROGRAMMED WITH CLAUDE",
    "2026",
};

static void draw_backdrop(void) {
    fill_gradient_v(0, GROUND_Y, RGB(0, 0, 0), RGB(0, 0, 40));
    fill_rect(0, GROUND_Y, SCR_W, SCR_H - GROUND_Y, 0);
    draw_stars();
    draw_ground();
}

void game_render(uint16_t *fb) {
    FB = fb;
    gfx_hires = false;
    draw_backdrop();
    screen_draw();
}

void game_draw(void) {
    gfx_hires = true;
    draw_backdrop();
    screen_draw();
}

static void draw_fuel_gauge(void) {
    draw_text(44, 1, "F", C_GREEN, 1);
    if (gfx_hires) { draw_fuel_gauge_art(51, 2); return; }
    fill_rect(51, 2, 52, 5, RGB(70, 70, 80));
    if (fuel_bar_shown()) fill_rect(52, 3, fuel_bar_w(), 3, fuel_colour());
    for (int k = 1; k < 10; k++) pset(52 + k * 5, 6, C_NIGHT);   // one mark per SHIELD_COST
}

static void draw_spare_ships(void) {
    for (int k = 0; k < G.lives && k < 5; k++) {
        int x = 132 + k * 9;
        if (gfx_hires) { draw_spare_ship_art(x, 2); continue; }
        fill_rect(x, 3, 7, 2, C_WHITE);
        pset(x + 1, 2, C_WHITE); pset(x + 7, 4, C_CYAN);
    }
}

static void draw_hud(void) {
    char buf[24];
    fill_rect(0, 0, SCR_W, HUD_H - 1, C_NIGHT);
    if (gfx_hires) draw_hud_rule_art();
    snprintf(buf, sizeof buf, "%06lu", (unsigned long)G.score);
    draw_text(1, 1, buf, C_WHITE, 1);
    draw_fuel_gauge();
    snprintf(buf, sizeof buf, "B%02d", G.bombs);
    draw_text(108, 1, buf, G.bombs ? C_ORANGE : C_RED, 1);
    draw_spare_ships();
    snprintf(buf, sizeof buf, "HI%06lu", (unsigned long)G.hiscore);
    draw_text(SCR_W - text_w(buf, 1) - 1, 1, buf, C_PURPLE, 1);
}

static void draw_tank_pointer(void) {
    for (int i = 0; i < MAX_ENT; i++) {
        const ent_t *e = &G.ents[i];
        if (e->type == E_TANK && e->x - G.camx > SCR_W - 4 && (G.frame & 8)) draw_text(SCR_W - 34, GROUND_Y - 12, "TANK>", C_RED, 1);
    }
}

void draw_play(void) {
    char buf[32];
    draw_entities();
    draw_particles();
    if (G.alive && G.state != GS_OVER) {
        bool blink = G.invuln > 0 && (G.frame & 2);
        if (!blink) draw_ship(G.px, G.py, G.bay);
        if (G.shield > 0) draw_shield(G.px, G.py);
    }
    draw_tank_pointer();
    draw_bomb_line();
    draw_hud();
    snprintf(buf, sizeof buf, "MISSION %d: %s", G.level + 1, LV()->goal);
    draw_text_c(127, buf, C_PURPLE, 1);
}

void draw_intro(void) {
    char buf[32];
    draw_play();
    snprintf(buf, sizeof buf, "MISSION %d", G.level + 1);
    draw_text_c(40, buf, C_YELLOW, 2);
    draw_text_c(62, LV()->goal, C_WHITE, 1);
    if (G.loop) { snprintf(buf, sizeof buf, "WAVE %d", G.loop + 1); draw_text_c(74, buf, C_RED, 1); }
}

void draw_clear(void) {
    char buf[32];
    draw_play();
    draw_text_c(44, "MISSION COMPLETE", C_GREEN, 2);
    snprintf(buf, sizeof buf, "FUEL BONUS %d", G.fuel / FUEL_BONUS);
    draw_text_c(66, buf, C_WHITE, 1);
}

void draw_over(void) {
    draw_play();
    draw_text_c(50, "GAME OVER", C_RED, 3);
}

void draw_win(void) {
    draw_play();
    draw_text_c(40, "ALL TARGETS", C_YELLOW, 2);
    draw_text_c(60, "DESTROYED!", C_YELLOW, 2);
    draw_text_c(84, "NEXT WAVE IS FASTER", C_WHITE, 1);
}

// spins about its vertical axis (width = cos) while it zooms in
static void draw_logo(int t) {
    static const char *const LOGO = "SKY STRIKE";
    const int lw = text_w(LOGO, 1);
    float k = t >= LOGO_SPIN ? 1.0f : (float)t / LOGO_SPIN;
    float ease = 1.0f - (1.0f - k) * (1.0f - k) * (1.0f - k);
    float ang = (1.0f - ease) * 3.0f * 6.2831853f;
    // cos: parabola approximation, cubic-corrected
    float a = ang; while (a > 3.1415927f) a -= 6.2831853f;
    float x = a < 0 ? -a : a;                                // |a| in [0, pi]
    float c = 1.0f - 2.0f * x / 3.1415927f;
    c = c * (1.5f - 0.5f * c * c);
    float zoom = 0.25f + 0.75f * ease;
    float sx = 3.0f * zoom * c, sy = 3.0f * zoom;
    if (sx > -0.06f && sx < 0.06f) return;
    int cx = SCR_W / 2, top = 17 + (int)((1.0f - zoom) * 10);
    int hw = (int)(lw * (sx < 0 ? -sx : sx) / 2) + 1, hh = (int)(7 * sy);
    if (gfx_hires) { draw_logo_art(cx, top, sx, sy); return; }
    bool back = sx < 0;
    for (int layer = 0; layer < 2; layer++) {               // shadow, face
        uint16_t col = layer ? (back ? RGB(200, 120, 20) : C_YELLOW) : C_ORANGE;
        int oy = layer ? 0 : 1;
        for (int y = 0; y < hh; y++) {
            float v = y / sy;
            for (int dx = -hw; dx <= hw; dx++) {
                float u = dx / sx + lw / 2.0f;
                if (u < 0 || u >= lw || v >= 7) continue;
                if (text_pixel(LOGO, u, v)) pset(cx + dx, top + y + oy, col);
            }
        }
    }
}

void draw_title(void) {
    char buf[32];
    draw_logo(LOGO_SPIN);
    snprintf(buf, sizeof buf, "< MISSION %d >", G.title_sel + 1);
    draw_text_c(62, buf, C_WHITE, 1);
    draw_text_c(74, LEVELS[G.title_sel].goal, C_PURPLE, 1);
    int sx = (int)(G.frame % 300) - 30;
    draw_ship(sx, 112 - 5 - (int)((G.frame / 8) % 2), false);
    snprintf(buf, sizeof buf, "HI %06lu", (unsigned long)G.hiscore);
    draw_text_c(127, buf, C_PURPLE, 1);
}

void draw_logo_page(void) {
    int t = LOGO_TICKS - G.timer;
    draw_logo(t);
    if (t > LOGO_SPIN + 10) {
        int n = (int)(sizeof CREDITS / sizeof CREDITS[0]);
        for (int i = 0; i < n; i++)
            if (t > LOGO_SPIN + 10 + i * 20)
                draw_text_c(58 + i * 16, CREDITS[i], i == n - 1 ? C_PURPLE : C_WHITE, 1);
    }
    int sx = (int)((t * 3) % 300) - 30;
    draw_ship(sx, 106, 0);
}

void draw_scores_page(void) {
    char buf[40];
    draw_text_c(14, "HIGH SCORES", C_YELLOW, 2);
    for (int i = 0; i < NHS; i++) {
        const hs_t *h = &high_scores[i];
        int y = 40 + i * 15;
        snprintf(buf, sizeof buf, "%d.", i + 1);
        draw_text(40, y, buf, C_PURPLE, 1);
        snprintf(buf, sizeof buf, "%06lu", (unsigned long)h->score);
        draw_text(64, y, buf, i == 0 ? C_YELLOW : C_WHITE, 1);
        if (h->loop) snprintf(buf, sizeof buf, "WAVE %d MISSION %d", h->loop + 1, h->level + 1);
        else snprintf(buf, sizeof buf, "MISSION %d", h->level + 1);
        draw_text(116, y, buf, C_CYAN, 1);
    }
}

typedef struct { int x, y, type; const char *name; } points_row_t;
static const points_row_t POINTS[] = {
    {4,   23, E_HOUSE,    "HOUSE"},
    {4,   37, E_TOWER,    "TOWER"},
    {4,   51, E_ICBM,     "MISSILE"},
    {4,   65, E_MINITANK, "TANK"},
    {124, 23, E_JET,      "JET"},
    {124, 37, E_BOMBER,   "BOMBER"},
    {124, 51, E_BALLOON,  "BALLOON"},
    {124, 65, E_CRATE,    "CRATE"},
};

static void draw_points_icon(int x, int y, int type) {
    if (gfx_hires) { draw_points_icon_art(x, y, type); return; }
    switch (type) {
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
}

void draw_points_page(void) {
    char buf[40];
    draw_text_c(3, "SCORE TABLE", C_YELLOW, 2);
    for (size_t i = 0; i < sizeof POINTS / sizeof POINTS[0]; i++) {
        const points_row_t *r = &POINTS[i];
        draw_points_icon(r->x, r->y, r->type);
        draw_text(r->x + 22, r->y + 1, r->name, C_TEXT, 1);
        snprintf(buf, sizeof buf, "%d", r->type == E_CRATE ? CRATE_PTS : KINDS[r->type].pts);   // (a crate is worth catching)
        draw_text(r->x + 112 - text_w(buf, 1), r->y + 1, buf, C_YELLOW, 1);
    }
    snprintf(buf, sizeof buf, "MISSILE SHOT IN FLIGHT  %d", KINDS[E_ICBM_UP].pts);
    draw_text_c(83, buf, C_TEXT, 1);
    snprintf(buf, sizeof buf, "MISSION TARGET  %d X MISSION", TARGET_PTS);
    draw_text_c(96, buf, C_ORANGE, 1);
    snprintf(buf, sizeof buf, "FUEL LEFT / %d = BONUS", FUEL_BONUS);
    draw_text_c(109, buf, C_GREEN, 1);
}
