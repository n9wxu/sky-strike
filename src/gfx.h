// Shared drawing, font and RNG.
//
// The game works in game pixels: SCR_W x SCR_H (240x135). Each call draws into the RGB565
// framebuffer FB (the Pico, the tests), or, while gfx_hires is set, through canvas.h at the
// display's own resolution.
#pragma once
#include "game.h"
#include "canvas.h"

#define RGB(r, g, b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))

extern uint32_t rng_s;
uint32_t rnd(void);
int rndi(int lo, int hi);
float rndf(float lo, float hi);

extern bool gfx_hires;

typedef struct sprite_s { uint8_t h; const char *const *rows; } sprite_t;
#define SPR(name) { (uint8_t)(sizeof(name) / sizeof(name[0])), name }
uint16_t pal(char c);
int spr_w(const sprite_t *s);

extern uint16_t *FB;   // SCR_W x SCR_H RGB565
static inline void pset(int x, int y, uint16_t c) {
    if (gfx_hires) canvas_rect((float)x, (float)y, 1, 1, c);
    else if ((unsigned)x < SCR_W && (unsigned)y < SCR_H) FB[y * SCR_W + x] = c;
}
void fill_rect(int x, int y, int w, int h, uint16_t c);
void fill_gradient_v(int y0, int y1, uint16_t c0, uint16_t c1);   // rows y0..y1-1, full width
void draw_sprite(const sprite_t *s, float x, float y, bool flip, uint16_t tint);  // flip: mirror; tint: one colour
int text_w(const char *s, int scale);
void draw_text(int x, int y, const char *s, uint16_t c, int scale);
void draw_text_c(int y, const char *s, uint16_t c, int scale);
// is the pixel at (u, v) of string s (drawn at scale 1, origin 0,0) lit?
bool text_pixel(const char *s, float u, float v);
