// Each draw_x draws at 240x135, or at gfx_scale 2 hands off to draw_x_hd.
#pragma once
#include "sky.h"
#include "sprites.h"

#define HD (gfx_scale == 2)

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
void draw_ship(int x, int y, int bay);
void draw_shield(int x, int y);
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

// draw_hd.c
void draw_tower_hd(int x, int y, int h, uint16_t tint);
void draw_icbm_hd(int x, int y, int w, int h, uint16_t tint, bool big);
void draw_bomb_hd(int cx, int cy, int age);
void draw_fire_hd(const ent_t *e, int sx);
void draw_shield_hd(int x, int y);
void draw_missile_hd(const ent_t *e, int sx, int y);
void draw_bullet_hd(int sx, int y, int w, uint16_t c);
void draw_package_hd(int sx, int y);
void draw_flak_hd(int sx, int y);
void draw_balloon_burner_hd(int sx, int y);
void draw_launch_pad_hd(int sx, int w);
void draw_ship_hd(int x, int y, int bay);
void draw_particle_hd(const part_t *p);
void draw_hud_icons_hd(void);
void draw_hud_rule_hd(void);
void draw_ground_hd(const level_t *L, int cam);
void draw_stars_hd(int cam);
void draw_bomb_line_hd(void);
