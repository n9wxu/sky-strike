// Each draw_x draws at 240x135, or with gfx_hires set hands off to draw_x_art.
#pragma once
#include "sky.h"
#include "sprites.h"

// render.c
void draw_title(void);
void draw_intro(void);
void draw_play(void);
void draw_clear(void);
void draw_over(void);
void draw_win(void);
void draw_logo_page(void);
void draw_scores_page(void);
void draw_points_page(void);

// draw.c
void draw_entities(void);
void draw_ship(float x, float y, int bay);
void draw_shield(float x, float y);
void draw_tower(int x, int y, int h, uint16_t tint);
void draw_icbm(int x, int y, int w, int h, uint16_t tint, bool big);
void draw_ground(void);
void draw_stars(void);
void draw_particles(void);
void draw_bomb_line(void);

// both resolutions
uint16_t fuel_colour(void);
int fuel_bar_w(void);                // 0..50
bool fuel_bar_shown(void);
bool shield_bright(void);
int bay_door_steps(int bay);         // 0..3
void bomb_heading(int age, float *c, float *s);
int star_x(int i, int cam);

// draw_art.c: the same at the display's own resolution (gfx_hires)
void draw_entity_art(const ent_t *e, float x, float y, bool flash);
void draw_ship_art(float x, float y, int bay);
void draw_shield_art(float x, float y);
void draw_ground_art(const level_t *L);
void draw_stars_art(void);
void draw_particles_art(void);
void draw_blasts_art(void);
void draw_bomb_line_art(void);
void draw_hud_rule_art(void);
void draw_fuel_gauge_art(float x, float y);
void draw_spare_ship_art(float x, float y);
void draw_logo_art(float cx, float top, float sx, float sy);
void draw_points_icon_art(int x, int y, int type);
