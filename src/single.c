// SKY STRIKE on its own: the game.h calls each platform makes (game_init, game_step,
// game_render, ...) go straight to the one game. (In Pico Arcade a menu sits here.)
#include "game.h"

extern const arcade_game_t game_sky;
static const arcade_game_t *const LIST[] = {&game_sky};
const arcade_game_t *const *arcade_games = LIST;        // (the Pico's benchmark runs through this list)
int arcade_n_games = 1;

void game_init(uint32_t seed) { game_sky.init(seed ? seed : 1); }
void game_menu(void) {}
// step() returns true when B is pressed on the title (in the arcade: back to the menu); here there is
// nowhere to go back to, so the title simply stays
void game_step(const input_t *in) { (void)game_sky.step(in); }
void game_render(uint16_t *fb) { game_sky.render(fb); }
int game_controls(void) { return game_sky.controls ? game_sky.controls() : 0; }
int game_hires(void) { return game_sky.hires; }
int game_tick_hz(void) { return game_sky.tick_hz > 0 ? game_sky.tick_hz : GAME_FPS; }
