// Ticks are GAME_FPS (30) a second, distances game pixels of the 240x135 screen.
#pragma once
#include "game.h"

// the screen
#define HUD_H        10
#define GROUND_Y     122

// the ship
#define SHIP_W       18
#define SHIP_H       7
#define SHIP_MIN_Y   19           // below the supply plane
#define SHIP_MAX_Y   92
#define TOWER_H      34
#define BOMB_LINE    (GROUND_Y - TOWER_H - SHIP_H + 2)  // the bay opens only low enough to clip a tower
#define BAY_TICKS    10           // bombs still drop while the doors close
#define SPEED_SLOW   2.0f
#define SPEED_FAST   3.2f
#define THR_UP       (1.0f / 45)
#define THR_DOWN     (1.0f / 30)
#define THR_COAST    (1.0f / 240)
#define SHIP_X_SLOW  20.0f
#define SHIP_X_FAST  165.0f
#define AIR_X2       2.0f         // every aircraft speed
#define SHIP_X       (AIR_X2 * 0.9f)
#define FUEL_MAX     3000
#define FUEL_BURN    1
#define FUEL_SHOT    4
#define SHIELD_COST  (FUEL_MAX / 10)
#define SHIELD_TICKS GAME_FPS
#define BOMBS_MAX    30
#define LIVES_START  3
#define GUN_COOLDOWN  6
#define BOMB_COOLDOWN 10
#define BULLET_SPEED 7.0f
#define BULLET_TICKS 32
#define RESPAWN_TICKS 70
#define RESPAWN_SAFE  75
#define CRATE_PTS    50           // enemies: KINDS
#define TARGET_PTS   1000         // x the mission
#define FUEL_BONUS   10           // fuel per bonus point

// the enemy
#define TANK_LEAD    90
#define TANK_ACCEL   0.07f
#define TANK_REV     2.0f
#define GM_FUEL      55
#define GM_RELOAD    GAME_FPS
#define GM_SPEED     3.1f
#define GM_TURN      0.085f       // ~radians per tick
#define FIRE_TICKS   36
#define FIRE_W       14
#define FIRE_H       10
#define BALLOONS_MAX 5
#define BOMBER_RETURNS 2
#define WAVE_HARDER  0.25f

// the missions
#define FIRST_JET    8
#define SCENERY_FIRST 200
#define SCENERY_GAP_MIN 28
#define SCENERY_GAP_MAX 72
#define TARGET_GAP   70
#define TARGET_RETRY 500

// screens
#define INTRO_TICKS  75
#define INTRO_TICKS_DEMO 40
#define CLEAR_TICKS  120
#define OVER_TICKS   150
#define OVER_SKIP    110          // a button skips once the timer is below
#define WIN_TICKS    210
#define TITLE_IDLE   300
#define DEMO_TICKS   450
#define LOGO_SPIN    70
#define LOGO_TICKS   240
#define SCORES_TICKS 180
#define POINTS_TICKS 240
