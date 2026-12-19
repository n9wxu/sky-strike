// canvas.h drawn with SDL3's renderer, from the sprite sheet built into the program.
#pragma once
#include <SDL3/SDL.h>
#include "canvas.h"

bool canvas_sdl_init(SDL_Renderer *ren, int pixels_high);   // pixels_high: the display's, which picks the sheet
void canvas_sdl_begin(void);                                // each frame, before game_draw()
