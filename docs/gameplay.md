# Sky Strike: game-play notes

How the game plays, with the numbers that make it play that way: enough to build it again
on another platform (Pico Arcade ports from this). The code in `src/sky/` is the reference;
`src/sky/tuning.h` holds most of the numbers below.

## Units

- Screen 240 x 135 game pixels. A 10 px score bar at the top; the ground starts at row 122.
- Time in ticks. Everything is tuned at **30 ticks a second** and played at **24**, so the
  whole game runs at 80% of its tuned speed. Speeds are pixels per tick; seconds below are
  tuned seconds (30 ticks), 25% longer when played.
- The ground scrolls right to left. World x grows to the right; the camera is the world x of
  the screen's left edge.

## Controls

| Input | Play | Title |
|---|---|---|
| Up / down | climb / dive | choose the mission to start from |
| Right | open the throttle | |
| Left | close the throttle | |
| A | bombs (bay open) or gun (bay shut) | start |
| B | shield (a press, not a hold) | |
| Start | | start |

There is no pause: the joystick button was pressed by accident too often.

## The ship

- **Height**: y from 19 (just under the supply plane's lane) to 92. Climb and dive at 2.88 px/tick.
- **Throttle**: 0 (cruise) to 1 (full). Right raises it to full in 1.5 s; left lowers it to
  cruise in 1 s; with neither it eases back to cruise over 8 s. The ground scrolls at 2.0 px/tick
  at cruise and 3.2 at full.
- **Place on the screen shows the speed**: the ship's x goes from 20 (cruise) to 165 (full),
  eased with smoothstep (3t² - 2t³) of the throttle.
- **Bomb bay**: opens only when the ship is low enough to clip the top of a radio tower
  (ship y >= ground - tower height (34) - ship height (7) + 2 = 83). The doors take 10 ticks to
  open or close, and bombs still drop while they close: climbing just after release still bombs.
- **A, bay open**: a bomb every 10 ticks (30 bombs). The bomb takes the ship's ground speed and
  climb speed: climbing as you let go **tosses** it forward and up, the way to reach over a tower
  or to hit the tank.
- **A, bay shut**: a gun round every 6 ticks, 7 px/tick for 32 ticks; it costs 4 fuel.
- **Fuel**: 3000, 1 a tick. With none left the engine stops: no control, the ship glides down
  (gravity 0.04) into the ground.
- **Shield (B)**: 1 s for 300 fuel (a tenth). Rams through anything that flies (it scores the
  ram points), except the mission target; ground scenery just passes.
- **Lives**: 3. A lost ship explodes; 70 ticks later a new one appears at cruise, y 30, with full
  fuel and bombs and 75 ticks in which nothing can hit it. Flak, enemy bullets, balloons and
  guided missiles are cleared away for it. With no lives left: game over.

## Bombs and fire

- A bomb falls with gravity 0.12 and air drag (x speed x 0.992 a tick). It is drawn flat at
  release, nose-down after 22 ticks.
- Where it meets the ground, or anything standing on it, it goes off: a **ground fire** 14 x 10 px
  that keeps 90% of the bomb's x speed, slides on (x speed x 0.95 a tick) and burns 36 ticks. It
  destroys everything it slides into, once per fire.
- **Trees and cacti are tough**: a bomb that hits one is a dud (no fire), and fires slide past
  them without harm.

## Supply plane and crates

- A supply plane crosses the top of the screen (first after 8 to 14 s, then every 20 to 28 s) and
  drops a crate on a parachute somewhere between x 60 and 170.
- Fly into the crate: full fuel and bombs, 50 points.
- A crate that lands goes off like a bomb (ground fire).
- A jet that flies into the crate: through the parachute, the package falls free as a bomb (it
  can even destroy the mission target); into the package, it blows up. The jet is lost either way.
- A balloon or a bomber that flies into the supply plane destroys it.

## The enemy

All aircraft speeds below are already doubled from the first tuning (every aircraft moves 2x).

- **Jets**: from the right at about 6.4 px/tick, at a random height. Where jets shoot, sometimes a
  formation of three; each fires one round aimed at the ship's height (5.5 px/tick) if it is still
  30 px or more ahead of the ship. In jet missions the first jet comes at once.
- **Bombers**: from the right at 1.8 px/tick, two hits. Once one is behind the ship it speeds up
  (to 2.8) and overtakes again, twice at most. It drops hot-air balloons now and then (at most 5 up).
- **Hot-air balloons**: follow the ship slowly for 12 s, bobbing, then float away up and left.
  They never touch the ground.
- **ICBMs** (missions 3 and 5): stand in the scenery; when the ship is within 100 px ahead of one
  it may launch (1 in 51 a tick), accelerating straight up. A standing one can be bombed (100);
  one in flight can be shot (150).
- **Small tanks** (mission 5): creep left (0.4 px/tick) and, while on screen, fire flak every
  70 to 140 ticks, aimed at where the ship will be in 34 ticks, give or take 14 px across and
  10 px up or down.
- **The tank** (missions 2 and 4, the target): tries to stay 90 px ahead of the ship but changes
  speed only 0.07 a tick, and its top speed sits between cruise and full throttle: open the
  throttle to catch it, and it pulls away at cruise (or while it reverses). Off the right edge a
  blinking "TANK>" shows where it is. In mission 4 it is a **missile tank**: it speeds up 20% when
  a bomb is coming down on it, and launches a guided missile every second while on screen. The
  missile flies 55 ticks at 3.1 px/tick, turning at most 0.085 rad a tick toward the ship (a late
  dodge beats it), then falls.

## The missions

| # | Goal | Ground | Scenery | Enemy | Target |
|---|---|---|---|---|---|
| 1 | Bomb the radar | green | trees 35%, houses 40%, towers 25% | supply plane only | radar, 1450 px in |
| 2 | Destroy the tank | desert | cacti 70%, gaps 30% | jets | tank, top speed 2.85 |
| 3 | Bomb the missile | blue | trees 25%, houses 25%, towers 15%, ICBMs 35% | bombers, launching ICBMs | big ICBM (2 hits), 1700 px in |
| 4 | Stop the tank | sand | as mission 2 | jets in formation, shooting | missile tank, top speed 3.0 |
| 5 | Bomb the HQ | red | houses 25%, towers 20%, ICBMs 25%, small tanks 30% | everything | HQ (3 hits), 2100 px in |

- Scenery comes every 28 to 72 px. A target that scrolls past unhit comes round again 500 px on.
- Destroying the target completes the mission: the ship pulls up and flies off the top right
  (untouchable), and the fuel left adds a bonus.
- After mission 5, the next **wave** starts at mission 1 with a ship to spare, and is harder:
  each wave adds 25% to the tank's top speed (still kept below full throttle) and to how often
  jets and bombers come, and 2.5% to the jets' speed.

## Scoring

| | Points |
|---|---|
| House | 30 |
| Tower | 50 |
| ICBM on the ground | 100 |
| ICBM in flight (shot) | 150 |
| Small tank | 200 |
| Jet | 100 (also rammed) |
| Bomber | 150 |
| Balloon, enemy bullet | 20 |
| Guided missile (shot) | 50 |
| Anything else rammed with the shield | 20 |
| Crate caught | 50 |
| Mission target | 1000 x the mission's number |
| Mission bonus | fuel left / 10 |

## Screens

- **Title**: the logo, "< MISSION n >" and its goal, the high score; up/down picks the mission.
- **Mission intro**: "MISSION n", the goal, and the wave from the second on; 2.5 s, or A.
- **Mission complete**: 4 s, with the fuel bonus.
- **Game over**: 5 s; a button skips it after the first 1.3 s.
- **All targets destroyed**: 7 s, then the next wave.

## Attract mode

Left untouched on the title for 10 s, the game plays itself, silently, and any button returns to
the title:

1. A demo flight of each mission in turn, 15 s each (or until its one ship is lost). The pilot
   cruises high and guns aircraft level with it, drops to the bomb line for anything worth a bomb
   (the target first), predicts where a bomb would land and walks that point onto the target,
   hops radio towers, and raises the shield when something is about to hit it. Its score is shown
   but never recorded.
2. The logo spins into place (three turns about its vertical axis while zooming in), then the
   credits appear under it.
3. The top five scores (kept in RAM while the machine is on; defaults 20000, 15000, 10000, 5000, 2500).
4. The score table.

## Sound

- Music: a title theme, one tune per mission, a victory tune after mission 5. Silent while the
  start, clear and game-over jingles play, and in the attract mode.
- An engine drone follows the scroll speed and changes when the bomb bay is open.
- Effects: gun, bomb release, explosion, big explosion, ship lost, crate, shield, jet, supply
  plane, flak, mission complete, mission start, game over, dud bomb.
