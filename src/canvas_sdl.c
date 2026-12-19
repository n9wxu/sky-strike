#include "canvas_sdl.h"
#include <math.h>

static SDL_Renderer *ren;
static SDL_Texture *sheet;
static const art_rect_t *frames;
static float unit;                // sheet pixels per game unit
static float scale, ox, oy;       // output pixels per game unit; where the game's picture starts

// Premultiplied, so that linear filtering does not darken the edges where art meets transparency.
static SDL_Texture *load_sheet(const unsigned char *png, size_t n) {
    SDL_Surface *s = SDL_LoadPNG_IO(SDL_IOFromConstMem(png, n), true);
    if (!s) return NULL;
    SDL_PremultiplySurfaceAlpha(s, false);
    SDL_Texture *t = SDL_CreateTextureFromSurface(ren, s);
    SDL_DestroySurface(s);
    if (!t) return NULL;
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
    return t;
}

// the 16 px sheet from 1440 lines up, where 8 px art would be stretched to blur
static bool wants_big_sheet(int pixels_high) { return pixels_high >= 1440; }

bool canvas_sdl_init(SDL_Renderer *r, int pixels_high) {
    ren = r;
    bool big = wants_big_sheet(pixels_high);
    sheet = big ? load_sheet(ART_SHEET_U16, ART_SHEET_U16_SIZE) : load_sheet(ART_SHEET_U8, ART_SHEET_U8_SIZE);
    frames = big ? ART_FRAMES_U16 : ART_FRAMES_U8;
    unit = big ? 16 : 8;
    return sheet != NULL;
}

// the largest 16:9 picture that fits, centred, black around it
void canvas_sdl_begin(void) {
    int w, h;
    SDL_GetCurrentRenderOutputSize(ren, &w, &h);
    scale = fminf((float)w / SCR_W, (float)h / SCR_H);
    ox = floorf((w - SCR_W * scale) / 2);
    oy = floorf((h - SCR_H * scale) / 2);
    SDL_SetRenderClipRect(ren, NULL);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    SDL_SetRenderClipRect(ren, &(SDL_Rect){(int)ox, (int)oy, (int)ceilf(SCR_W * scale), (int)ceilf(SCR_H * scale)});
}

static SDL_FColor colour(uint16_t c) {
    return (SDL_FColor){((c >> 11) & 31) / 31.0f, ((c >> 5) & 63) / 63.0f, (c & 31) / 31.0f, 1};
}

static SDL_FRect on_screen(float x, float y, float w, float h) {
    return (SDL_FRect){ox + x * scale, oy + y * scale, w * scale, h * scale};
}

void canvas_rect(float x, float y, float w, float h, uint16_t c) {
    SDL_FColor k = colour(c);
    SDL_SetRenderDrawColorFloat(ren, k.r, k.g, k.b, 1);
    SDL_FRect r = on_screen(x, y, w, h);
    SDL_RenderFillRect(ren, &r);
}

void canvas_gradient_v(float y0, float y1, uint16_t top, uint16_t bottom) {
    SDL_FRect r = on_screen(0, y0, SCR_W, y1 - y0);
    SDL_FColor a = colour(top), b = colour(bottom);
    SDL_Vertex v[4] = {
        {{r.x, r.y}, a, {0, 0}}, {{r.x + r.w, r.y}, a, {0, 0}},
        {{r.x + r.w, r.y + r.h}, b, {0, 0}}, {{r.x, r.y + r.h}, b, {0, 0}},
    };
    static const int corners[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(ren, NULL, v, 4, corners, 6);
}

// drawn again, added on top, until it is nearly white
static void flash(const SDL_FRect *src, const SDL_FRect *dst, SDL_FlipMode flip) {
    SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_ADD_PREMULTIPLIED);
    for (int i = 0; i < 2; i++) SDL_RenderTextureRotated(ren, sheet, src, dst, 0, NULL, flip);
    SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
}

void canvas_art(const art_draw_t *d) {
    const art_asset_t *a = &ART_ASSETS[d->asset];
    const art_rect_t *f = &frames[a->first + d->frame];
    float fw = f->w / unit, fh = f->h / unit;
    float right = fw - a->left - a->box_w;
    float shown = d->show < 1 ? a->left + d->show * a->box_w : fw;
    float left = d->flip ? right : a->left;
    SDL_FRect src = {f->x, f->y, shown * unit, f->h};
    SDL_FRect dst = on_screen(d->x - left * d->sx, d->y - a->top * d->sy, shown * d->sx, fh * d->sy);
    SDL_FlipMode flip = d->flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    SDL_FColor k = d->tint ? colour(d->tint) : (SDL_FColor){1, 1, 1, 1};
    SDL_SetTextureColorModFloat(sheet, k.r, k.g, k.b);
    SDL_RenderTextureRotated(ren, sheet, &src, &dst, 0, NULL, flip);
    if (d->flash) flash(&src, &dst, flip);
}
