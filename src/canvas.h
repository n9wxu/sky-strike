// The picture at the display's own resolution: game_draw() describes it through these calls,
// in game units (the screen is SCR_W x SCR_H of them), and the platform scales them.
// canvas_none.c draws nothing, for builds that only draw 240x135 framebuffers.
#pragma once
#include "game.h"
#include "art.h"

typedef struct {
    int asset, frame;
    float x, y;            // where the asset's box goes: its top-left
    float sx, sy;          // scale, about the box's top-left (1: as drawn)
    float show;            // how much of the box's width is drawn, from the left (1: all)
    uint16_t tint;         // RGB565 that multiplies the art (greyscale art takes it as its colour); 0: none
    bool flip;             // mirrored left to right
    bool flash;            // lit up white: it has just been hit
} art_draw_t;

void canvas_art(const art_draw_t *d);
void canvas_rect(float x, float y, float w, float h, uint16_t c);
void canvas_gradient_v(float y0, float y1, uint16_t top, uint16_t bottom);   // full width

// the common case: one frame, unscaled
static inline void canvas_frame(int asset, int frame, float x, float y) {
    canvas_art(&(art_draw_t){.asset = asset, .frame = frame, .x = x, .y = y, .sx = 1, .sy = 1, .show = 1});
}
