// Shared drawing, font and RNG for the games.
//
// Games work in game pixels: SCR_W x SCR_H (240x135). The framebuffer has gfx_scale
// framebuffer pixels per game pixel: 1 on the Pico, 2 on the desktop and the web (480x270).
// pset/fill_rect draw game pixels (2x2 blocks at scale 2). Sprites can carry a
// hand-drawn double-size version (SPR2) that is used, pixel for pixel, at scale 2;
// text is smoothed at scale 2; the *_f helpers take fractional game coordinates and
// draw at full framebuffer resolution.
#pragma once
#include "game.h"

#define RGB(r, g, b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))

extern uint32_t rng_s;
uint32_t rnd(void);
int rndi(int lo, int hi);
float rndf(float lo, float hi);

extern int gfx_scale;                   // 1, 2, or for a hires game any even number up to 16; set by the platform
#define FB_W (SCR_W * gfx_scale)
#define FB_H (SCR_H * gfx_scale)
void gfx_set_scale(int s);

typedef struct sprite_s { uint8_t h; const char *const *rows; const struct sprite_s *hi; } sprite_t;
#define SPR(name) { (uint8_t)(sizeof(name) / sizeof(name[0])), name, NULL }
// a sprite with a double-size, more detailed version (exactly 2x the width and height)
#define SPR2(lo, hi2) { (uint8_t)(sizeof(lo) / sizeof(lo[0])), lo, &(const sprite_t)SPR(hi2) }
uint16_t pal(char c);
int spr_w(const sprite_t *s);

extern uint16_t *FB;   // current framebuffer, FB_W x FB_H RGB565
static inline void pset(int x, int y, uint16_t c) {        // one game pixel
    if ((unsigned)x >= SCR_W || (unsigned)y >= SCR_H) return;
    if (gfx_scale == 1) { FB[y * SCR_W + x] = c; return; }
    if (gfx_scale == 2) {
        uint16_t *p = FB + (y * 2) * (SCR_W * 2) + x * 2;
        p[0] = p[1] = p[SCR_W * 2] = p[SCR_W * 2 + 1] = c;
        return;
    }
    for (int j = 0; j < gfx_scale; j++)
        for (int i = 0; i < gfx_scale; i++) FB[(y * gfx_scale + j) * FB_W + x * gfx_scale + i] = c;
}
static inline void hpset(int hx, int hy, uint16_t c) {     // one framebuffer pixel
    if ((unsigned)hx < (unsigned)FB_W && (unsigned)hy < (unsigned)FB_H) FB[hy * FB_W + hx] = c;
}
void fill_rect(int x, int y, int w, int h, uint16_t c);
void fill_gradient_v(int y0, int y1, uint16_t c0, uint16_t c1);   // rows y0..y1-1, full width, smooth at scale 2
void draw_sprite(const sprite_t *s, float x, float y, bool flip, uint16_t tint);  // flip: mirror; tint: one colour
int text_w(const char *s, int scale);
void draw_text(int x, int y, const char *s, uint16_t c, int scale);
void draw_text_c(int y, const char *s, uint16_t c, int scale);
// is the pixel at (u, v) of string s (drawn at scale 1, origin 0,0) lit? u, v may be
// fractional: at gfx_scale 2 it samples the smoothed font
bool text_pixel(const char *s, float u, float v);

// fractional game coordinates, drawn at framebuffer resolution
void pset_f(float x, float y, uint16_t c);                   // a dot one framebuffer pixel big
void line_f(float x0, float y0, float x1, float y1, uint16_t c);
void disc_f(float cx, float cy, float r, uint16_t c);
void ring_f(float cx, float cy, float r, uint16_t c);
