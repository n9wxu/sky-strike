// Shared drawing, font and RNG (gfx.h).
#include "gfx.h"
#include <string.h>
#include <math.h>

bool gfx_hires;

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
    if (gfx_hires) { canvas_rect((float)x, (float)y, (float)w, (float)h, c); return; }
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCR_W) w = SCR_W - x;
    if (y + h > SCR_H) h = SCR_H - y;
    if (w <= 0 || h <= 0) return;
    for (int j = y; j < y + h; j++) {
        uint16_t *p = FB + j * SCR_W + x;
        for (int i = 0; i < w; i++) p[i] = c;
    }
}

static uint16_t mix565(uint16_t a, uint16_t b, int k, int n) {   // a + (b - a) * k / n
    int r = (a >> 11) + (((b >> 11) - (a >> 11)) * k) / n;
    int g = ((a >> 5) & 63) + ((((b >> 5) & 63) - ((a >> 5) & 63)) * k) / n;
    int bl = (a & 31) + (((b & 31) - (a & 31)) * k) / n;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

void fill_gradient_v(int y0, int y1, uint16_t c0, uint16_t c1) {
    if (gfx_hires) { canvas_gradient_v((float)y0, (float)y1, c0, c1); return; }
    int n = y1 - y0;
    for (int j = 0; j < n; j++) {
        int y = y0 + j;
        if (y < 0 || y >= SCR_H) continue;
        uint16_t c = mix565(c0, c1, j, n), *p = FB + y * SCR_W;
        for (int i = 0; i < SCR_W; i++) p[i] = c;
    }
}

// flip: mirror horizontally. tint: if nonzero, every pixel drawn in this colour.
void draw_sprite(const sprite_t *s, float x, float y, bool flip, uint16_t tint) {
    int px = (int)floorf(x + 0.5f), py = (int)floorf(y + 0.5f);
    int w = spr_w(s);
    for (int j = 0; j < s->h; j++) {
        const char *row = s->rows[j];
        for (int i = 0; i < w && row[i]; i++) {
            char ch = row[flip ? (w - 1 - i) : i];
            if (ch != '.') pset(px + i, py + j, tint ? tint : pal(ch));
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
    return FONT[k][(int)gx] >> (int)v & 1;
}

static int art_char(char ch) {
    const char *at = strchr(ART_FONT_CHARS, ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
    return at && *at ? (int)(at - ART_FONT_CHARS) : -1;
}

static int art_text_size(int scale) { return scale < ART_TEXT_SIZES ? scale : ART_TEXT_SIZES; }

static float art_advance(char ch, int scale) {
    int k = art_char(ch), size = art_text_size(scale);
    return k < 0 ? 0 : ART_TEXT_ADVANCE[size - 1][k] * (float)scale / (float)size;
}

static float art_text_w(const char *s, int scale) {
    float w = 0;
    for (; *s; s++) w += art_advance(*s, scale);
    return w;
}

int text_w(const char *s, int scale) {
    if (gfx_hires) return (int)ceilf(art_text_w(s, scale));
    return (int)strlen(s) * 6 * scale - scale;
}

static void draw_text_art(float x, int y, const char *s, uint16_t c, int scale) {
    int size = art_text_size(scale);
    float k = (float)scale / (float)size;
    for (; *s; x += art_advance(*s, scale), s++) {
        int frame = art_char(*s);
        if (frame <= 0) continue;
        canvas_art(&(art_draw_t){.asset = ART_TEXT_1 + size - 1, .frame = frame, .x = x, .y = (float)y,
                                 .sx = k, .sy = k, .show = 1, .tint = c});
    }
}

static void draw_glyph(int x, int y, char ch, uint16_t c, int scale) {
    int k = glyph_index(ch);
    if (k < 0) return;
    const uint8_t *g = FONT[k];
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 7; j++)
            if (g[i] >> j & 1) fill_rect(x + i * scale, y + j * scale, scale, scale, c);
}

void draw_text(int x, int y, const char *s, uint16_t c, int scale) {
    if (gfx_hires) { draw_text_art((float)x, y, s, c, scale); return; }
    for (; *s; s++, x += 6 * scale) draw_glyph(x, y, *s, c, scale);
}
void draw_text_c(int y, const char *s, uint16_t c, int scale) {
    if (gfx_hires) { draw_text_art((SCR_W - art_text_w(s, scale)) / 2, y, s, c, scale); return; }
    draw_text((SCR_W - text_w(s, scale)) / 2, y, s, c, scale);
}
