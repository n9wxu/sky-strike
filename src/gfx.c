// Shared drawing, font and RNG for the games (see gfx.h for the two resolutions).
#include "gfx.h"
#include <string.h>
#include <math.h>

int gfx_scale = 1;
// 1 (Pico), 2 (RX72N and the desktop), or any even scale up to 16 for a game that can
// draw at the screen's own resolution (arcade_game_t.hires)
void gfx_set_scale(int s) { gfx_scale = s <= 1 ? 1 : s >= 16 ? 16 : s & ~1; }

// ---------------------------------------------------------------- rng
uint32_t rng_s = 1;
uint32_t rnd(void) {
    rng_s ^= rng_s << 13; rng_s ^= rng_s >> 17; rng_s ^= rng_s << 5;
    return rng_s;
}
int rndi(int lo, int hi) { return lo + (int)(rnd() % (uint32_t)(hi - lo + 1)); }
float rndf(float lo, float hi) { return lo + (hi - lo) * (float)(rnd() & 0xFFFF) / 65535.0f; }

uint16_t pal(char c) {
    switch (c) {
    case 'W': return RGB(255, 255, 255);
    case 's': return RGB(190, 190, 200);
    case 'S': return RGB(130, 130, 145);
    case 'D': return RGB(70, 70, 80);
    case 'R': return RGB(230, 30, 30);
    case 'r': return RGB(140, 20, 20);
    case 'O': return RGB(255, 140, 0);
    case 'Y': return RGB(255, 230, 40);
    case 'G': return RGB(60, 220, 60);
    case 'g': return RGB(20, 130, 40);
    case 'B': return RGB(40, 90, 255);
    case 'b': return RGB(20, 40, 150);
    case 'C': return RGB(60, 230, 255);
    case 'P': return RGB(170, 60, 255);
    case 'M': return RGB(255, 60, 200);
    case 'N': return RGB(140, 80, 30);
    case 'T': return RGB(220, 180, 120);
    // extra shades, mostly for the detailed double-size sprites
    case 'K': return RGB(24, 24, 30);      // outline black
    case 'k': return RGB(48, 48, 58);
    case 'w': return RGB(225, 228, 238);
    case 'c': return RGB(20, 140, 180);
    case 'l': return RGB(130, 190, 255);
    case 'y': return RGB(200, 160, 20);
    case 'o': return RGB(200, 90, 0);
    case 'p': return RGB(110, 35, 170);
    case 'm': return RGB(160, 30, 120);
    case 'n': return RGB(90, 50, 20);
    case 'u': return RGB(170, 115, 60);
    case 't': return RGB(170, 130, 80);
    case 'L': return RGB(160, 255, 130);
    case 'h': return RGB(25, 80, 30);
    case 'e': return RGB(250, 200, 160);
    case 'E': return RGB(110, 15, 15);
    case 'q': return RGB(255, 160, 160);
    case 'Q': return RGB(255, 250, 200);   // warm light
    default:  return 0;
    }
}


int spr_w(const sprite_t *s) { return (int)strlen(s->rows[0]); }

// ---------------------------------------------------------------- framebuffer drawing
uint16_t *FB;

void fill_rect(int x, int y, int w, int h, uint16_t c) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCR_W) w = SCR_W - x;
    if (y + h > SCR_H) h = SCR_H - y;
    if (w <= 0 || h <= 0) return;
    int s = gfx_scale;
    for (int j = y * s; j < (y + h) * s; j++) {
        uint16_t *p = FB + j * FB_W + x * s;
        for (int i = 0; i < w * s; i++) p[i] = c;
    }
}

static uint16_t mix565(uint16_t a, uint16_t b, int k, int n) {   // a + (b - a) * k / n
    int r = (a >> 11) + (((b >> 11) - (a >> 11)) * k) / n;
    int g = ((a >> 5) & 63) + ((((b >> 5) & 63) - ((a >> 5) & 63)) * k) / n;
    int bl = (a & 31) + (((b & 31) - (a & 31)) * k) / n;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

void fill_gradient_v(int y0, int y1, uint16_t c0, uint16_t c1) {
    int s = gfx_scale, n = (y1 - y0) * s;
    if (n <= 0) return;
    for (int j = 0; j < n; j++) {
        int hy = y0 * s + j;
        if (hy < 0 || hy >= FB_H) continue;
        uint16_t c = mix565(c0, c1, j, n), *p = FB + hy * FB_W;
        for (int i = 0; i < FB_W; i++) p[i] = c;
    }
}

// flip: mirror horizontally. tint: if nonzero, every pixel drawn in this colour.
void draw_sprite(const sprite_t *s, float x, float y, bool flip, uint16_t tint) {
    int sc = gfx_scale;
    int hx = (int)floorf(x * sc + 0.5f), hy = (int)floorf(y * sc + 0.5f);
    int px = sc;                                    // framebuffer pixels per sprite pixel
    if (sc >= 2 && s->hi) { s = s->hi; px = sc / 2; }
    int w = spr_w(s);
    for (int j = 0; j < s->h; j++) {
        const char *row = s->rows[j];
        for (int i = 0; i < w && row[i]; i++) {
            char ch = row[flip ? (w - 1 - i) : i];
            if (ch == '.') continue;
            uint16_t c = tint ? tint : pal(ch);
            for (int dy = 0; dy < px; dy++)
                for (int dx = 0; dx < px; dx++) hpset(hx + i * px + dx, hy + j * px + dy, c);
        }
    }
}

// 5x7 font, column bytes, bit0 = top. ASCII 32..90.
static const uint8_t FONT[][5] = {
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},{0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00},{0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},{0x00,0x56,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},{0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63},{0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},
};
// EPX-smoothed 10x14 glyphs for scale 2, built on first use: row bits, bit 0 = left
static uint16_t HI_FONT[sizeof FONT / sizeof FONT[0]][14];
static bool hi_font_ready;
static bool glyph_px(const uint8_t *g, int x, int y) {
    return x >= 0 && x < 5 && y >= 0 && y < 7 && (g[x] >> y & 1);
}
static void build_hi_font(void) {
    for (unsigned k = 0; k < sizeof FONT / sizeof FONT[0]; k++) {
        const uint8_t *g = FONT[k];
        for (int y = 0; y < 7; y++)
            for (int x = 0; x < 5; x++) {
                bool P = glyph_px(g, x, y), A = glyph_px(g, x, y - 1), B = glyph_px(g, x + 1, y);
                bool C = glyph_px(g, x - 1, y), D = glyph_px(g, x, y + 1);
                bool p1 = P, p2 = P, p3 = P, p4 = P;
                if (C == A && C != D && A != B) p1 = A;
                if (A == B && A != C && B != D) p2 = B;
                if (D == C && D != B && C != A) p3 = C;
                if (B == D && B != A && D != C) p4 = D;
                HI_FONT[k][y * 2]     |= (uint16_t)((p1 << (x * 2)) | (p2 << (x * 2 + 1)));
                HI_FONT[k][y * 2 + 1] |= (uint16_t)((p3 << (x * 2)) | (p4 << (x * 2 + 1)));
            }
    }
    hi_font_ready = true;
}
static int glyph_index(int ch) {
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    return (ch < 32 || ch > 90) ? -1 : ch - 32;
}

bool text_pixel(const char *s, float u, float v) {
    if (u < 0 || v < 0 || v >= 7) return false;
    int cell = (int)(u / 6);
    if (cell >= (int)strlen(s)) return false;
    int k = glyph_index(s[cell]);
    if (k < 0) return false;
    float gx = u - cell * 6;
    if (gx >= 5) return false;
    if (gfx_scale >= 2) {
        if (!hi_font_ready) build_hi_font();
        return HI_FONT[k][(int)(v * 2)] >> (int)(gx * 2) & 1;
    }
    return FONT[k][(int)gx] >> (int)v & 1;
}

int text_w(const char *s, int scale) { return (int)strlen(s) * 6 * scale - scale; }
void draw_text(int x, int y, const char *s, uint16_t c, int scale) {
    if (gfx_scale >= 2 && !hi_font_ready) build_hi_font();
    int px = scale * gfx_scale / 2, hs = gfx_scale;       // framebuffer pixels per smoothed-glyph pixel
    for (; *s; s++, x += 6 * scale) {
        int k = glyph_index(*s);
        if (k < 0) continue;
        if (gfx_scale >= 2) {
            // smoothed glyph: each of its 10x14 pixels is px x px framebuffer pixels
            for (int j = 0; j < 14; j++)
                for (int i = 0; i < 10; i++)
                    if (HI_FONT[k][j] >> i & 1)
                        for (int dy = 0; dy < px; dy++)
                            for (int dx = 0; dx < px; dx++) hpset(x * hs + i * px + dx, y * hs + j * px + dy, c);
            continue;
        }
        const uint8_t *g = FONT[k];
        for (int i = 0; i < 5; i++)
            for (int j = 0; j < 7; j++)
                if (g[i] >> j & 1) fill_rect(x + i * scale, y + j * scale, scale, scale, c);
    }
}
void draw_text_c(int y, const char *s, uint16_t c, int scale) {
    draw_text((SCR_W - text_w(s, scale)) / 2, y, s, c, scale);
}


// ---------------------------------------------------------------- fractional, full-resolution drawing
static inline int fbx(float v) { return (int)floorf(v * gfx_scale + 0.5f); }

void pset_f(float x, float y, uint16_t c) { hpset(fbx(x), fbx(y), c); }

void line_f(float x0, float y0, float x1, float y1, uint16_t c) {
    int ax = fbx(x0), ay = fbx(y0), bx = fbx(x1), by = fbx(y1);
    int dx = bx > ax ? bx - ax : ax - bx, sx = ax < bx ? 1 : -1;
    int dy = by > ay ? ay - by : by - ay, sy = ay < by ? 1 : -1;
    int e = dx + dy;
    for (;;) {
        hpset(ax, ay, c);
        if (ax == bx && ay == by) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; ax += sx; }
        if (e2 <= dx) { e += dx; ay += sy; }
    }
}

void disc_f(float cx, float cy, float r, uint16_t c) {
    float s = (float)gfx_scale, R = r * s + 0.35f;
    int x0 = (int)floorf((cx - r) * s), x1 = (int)ceilf((cx + r) * s);
    int y0 = (int)floorf((cy - r) * s), y1 = (int)ceilf((cy + r) * s);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float dx = x + 0.5f - cx * s, dy = y + 0.5f - cy * s;
            if (dx * dx + dy * dy <= R * R) hpset(x, y, c);
        }
}

void ring_f(float cx, float cy, float r, uint16_t c) {
    float s = (float)gfx_scale, R = r * s + 0.35f, Ri = R - 1.0f;
    int x0 = (int)floorf((cx - r) * s) - 1, x1 = (int)ceilf((cx + r) * s) + 1;
    int y0 = (int)floorf((cy - r) * s) - 1, y1 = (int)ceilf((cy + r) * s) + 1;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float dx = x + 0.5f - cx * s, dy = y + 0.5f - cy * s, d = dx * dx + dy * dy;
            if (d <= R * R && d >= Ri * Ri) hpset(x, y, c);
        }
}
