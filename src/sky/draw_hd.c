#include "draw.h"
#include <math.h>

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

void draw_tower_hd(int x, int y, int h, uint16_t tint) {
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

void draw_icbm_hd(int x, int y, int w, int h, uint16_t tint, bool big) {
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
void draw_bomb_hd(int cx, int cy, int age) {
    float c, s;
    bomb_heading(age, &c, &s);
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

void draw_fire_hd(const ent_t *e, int sx) {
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

void draw_shield_hd(int x, int y) {
    float cx = (float)(x + SHIP_W / 2) + 0.5f, cy = (float)(y + 3) + 0.5f, rx = 13.5f, ry = 7.5f;
    uint16_t c = shield_bright() ? C_CYAN : C_BLUE;
    uint16_t c2 = shield_bright() ? RGB(20, 110, 170) : RGB(20, 40, 130);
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
void draw_missile_hd(const ent_t *e, int sx, int y) {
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

void draw_bullet_hd(int sx, int y, int w, uint16_t c) {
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

void draw_package_hd(int sx, int y) {
    int hx = sx * 2, hy = y * 2;
    hrect(hx, hy, 10, 6, RGB(140, 80, 30));
    for (int i = 0; i < 10; i++) { hpset(hx + i, hy, RGB(190, 130, 70)); hpset(hx + i, hy + 5, RGB(90, 50, 20)); }
    for (int j = 0; j < 6; j++) { hpset(hx, hy + j, RGB(190, 130, 70)); hpset(hx + 9, hy + j, RGB(90, 50, 20)); }
    hrect(hx + 2, hy, 2, 6, RGB(255, 230, 40)); hrect(hx + 6, hy, 2, 6, RGB(255, 230, 40));
    hpset(hx + 2, hy, RGB(255, 250, 200)); hpset(hx + 6, hy, RGB(255, 250, 200));
    hpset(hx + 3, hy + 5, RGB(200, 160, 20)); hpset(hx + 7, hy + 5, RGB(200, 160, 20));
    hpset(hx + 9, hy, RGB(140, 80, 30));
}

void draw_flak_hd(int sx, int y) {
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

void draw_balloon_burner_hd(int sx, int y) {
    float cx = (float)sx + 4.5f, cy = (float)y + 7.9f;
    float f = (float)((G.frame / 3) % 4);
    disc_f(cx, cy - 0.1f, 0.95f + 0.1f * f, RGB(255, 140, 0));
    disc_f(cx, cy, 0.6f + 0.1f * f, RGB(255, 230, 40));
    disc_f(cx, cy + 0.15f, 0.3f, RGB(255, 255, 230));
}

void draw_launch_pad_hd(int sx, int w) {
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

void draw_ship_hd(int x, int y, int bay) {
    // afterburner: tapering flame trailing from the engine
    int len = 4 + (G.frame & 1) * 2 + ((G.frame >> 1) & 1) * 2;
    for (int k = 0; k < len; k++) {
        int hx = x * 2 - 1 - k;
        uint16_t c = k < 1 ? RGB(255, 250, 200) : k < 3 ? RGB(255, 230, 40) : k < 5 ? RGB(255, 140, 0) : RGB(210, 70, 10);
        if (k < len - 2) { hpset(hx, y * 2 + 6, c); hpset(hx, y * 2 + 7, c); }
        else hpset(hx, y * 2 + 6 + (k & 1), c);
    }
    // bay doors swing down on hinges under the fuselage
    int n = bay_door_steps(bay);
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

void draw_particle_hd(const part_t *p) {
    float px = p->x - G.camx + 0.5f, py = p->y + 0.5f;
    float r = 0.35f + (float)p->life * 0.028f;
    if (p->life > 6) line_f(px, py, px - p->vx * 0.9f, py - p->vy * 0.9f, c_mul(p->col, 9));   // motion streak
    disc_f(px, py, r, p->col);
    if (p->life > 18) disc_f(px, py, r * 0.45f, c_mix(p->col, RGB(255, 255, 255), 10, 16));
}

void draw_hud_icons_hd(void) {
    // fuel gauge: bevelled trough, gradient bar, tick marks
    int fw = fuel_bar_w();
    uint16_t fc = fuel_colour();
    for (int i = 0; i < 104; i++) {
        hpset(102 + i, 4, RGB(40, 40, 52)); hpset(102 + i, 13, RGB(110, 110, 125));
        for (int j = 5; j < 13; j++) hpset(102 + i, j, c_mul(RGB(70, 70, 80), 18 - (j - 5)));
    }
    for (int j = 4; j < 14; j++) { hpset(102, j, RGB(40, 40, 52)); hpset(205, j, RGB(110, 110, 125)); }
    if (fuel_bar_shown()) {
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

void draw_ground_hd(const level_t *L, int cam) {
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

void draw_stars_hd(int cam) {
    for (int i = 0; i < NSTARS; i++) {
        int x = star_x(i, cam);
        int hx = x * 2 + (int)(hash2((uint32_t)i, 3u) & 1u), hy = G.stars[i].y * 2 + (int)((hash2((uint32_t)i, 4u) >> 3) & 1u);
        bool twinkle = ((G.frame / 4 + (uint32_t)i * 7u) % 23u) == 0;
        if (G.stars[i].layer == 3) {
            uint16_t c = RGB(215, 215, 255);
            hpset(hx, hy, c); hpset(hx + 1, hy, c); hpset(hx, hy + 1, c); hpset(hx + 1, hy + 1, c);
            uint16_t g = RGB(70, 70, 120);
            hpset(hx - 1, hy, g); hpset(hx + 2, hy, g); hpset(hx, hy - 1, g); hpset(hx, hy + 2, g);
            hpset(hx + 1, hy - 1, g); hpset(hx + 1, hy + 2, g); hpset(hx - 1, hy + 1, g); hpset(hx + 2, hy + 1, g);
            if (twinkle) { uint16_t w = RGB(255, 255, 255); hpset(hx - 2, hy, g); hpset(hx + 3, hy + 1, g); hpset(hx + 1, hy - 2, g); hpset(hx, hy + 3, g); hpset(hx, hy, w); }
        } else if (G.stars[i].layer == 2) {
            hpset(hx, hy, RGB(130, 130, 185)); hpset(hx + 1, hy, RGB(70, 70, 110));
        } else {
            hpset(hx, hy, twinkle ? RGB(120, 120, 170) : RGB(60, 60, 100));
        }
    }
}

// the line under the HUD bar
void draw_hud_rule_hd(void) {
    for (int i = 0; i < FB_W; i++) hpset(i, 2 * (HUD_H - 1) - 1, RGB(30, 30, 70));
}

// the bomb-bay line marker on the left edge
void draw_bomb_line_hd(void) {
    for (int j = 0; j < 6; j++) {
        hpset(0, BOMB_LINE * 2 + j, RGB(255, 170, 30)); hpset(1, BOMB_LINE * 2 + j, C_ORANGE);
        if (j > 0 && j < 5) hpset(2, BOMB_LINE * 2 + j, RGB(200, 90, 0));
    }
}
