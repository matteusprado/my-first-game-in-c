# Top-down Shooter

A small top-down zombie shooter written in C with [raylib](https://www.raylib.com). Explore 5 maps of buildings, rooms and doors and find the **exit** of each one, which is always heavily guarded by zombies. You win a level by escaping through it. Each level has more zombies, and they're faster.

Zombies stand still and look around until they spot you. The cone in front of each one shows what it can see:

- **Yellow:** it hasn't seen you.
- **Red:** it sees you, is chasing you and shooting at you.
- **Orange:** it lost you and is walking to where it last saw you.

Walls and closed doors block their sight. Doors open when you walk into them and stay open.

## Controls

| Key | Action |
|---|---|
| W A S D | Move |
| Mouse | Aim the crosshair |
| Left click | Shoot |
| P | Pause |
| 1 2 3 | Buy / equip a gun in the shop |
| Letters, digits, Backspace | Type your name for the ranking |
| Enter | Save your name / continue / play again |
| Esc | Menu: resume, options, quit |
| Arrows, Enter, Esc | Move through the menu, change a value, select, go back |

## Options

Press Esc and choose **Options**:

- **Resolution:** the size the game is drawn at. You can pick common sizes that fit your monitor, plus the monitor's own size. Any screen shape is filled without stretching or black bars. On screens that aren't 16:9 the edges are cropped a little, so you never see more of a map than it was designed for.
- **Display:** fullscreen (borderless, covering the monitor) or windowed. A window is the size of the resolution, centered on the screen.
- **Mouse sensitivity:** how fast the crosshair moves, from 0.25 to 3.

Changes take effect when you choose **Apply**. Back or Esc discards them. Settings are saved next to the executable in `settings.txt`. Delete that file to go back to the defaults (fullscreen at the monitor's resolution, sensitivity 1).

## Zombies

You have 100 HP. Every zombie is the same size, but the red ones are tougher:

| Zombie | Health | Shots to kill | Contact damage | Shot damage | Fires every |
|---|---|---|---|---|---|
| Small | 120 | 6 | 10 | 5 | 1 s |
| Big (red) | 280 | 14 | 20 | 12 | 0.5 s |

Shots to kill are with the pistol.

- When a zombie spots you it waits half a second, then shoots orange bullets at you. They are slower than yours, so you can dodge them.
- After a hit you blink and are invincible for 2 seconds.
- Shooting a zombie makes it turn and come looking for you.
- Zombies hear your gunshots up to 480 px away, or half that through walls, and come looking where you fired from.
- Your health refills at the start of each level.

## Guns

You start with the pistol. Between levels, the shop sells better guns for the points you earned; press 1, 2 or 3 to buy a gun or equip one you own.

| Gun | Price | Damage | Notes |
|---|---|---|---|
| Pistol | free | 20 | 3 shots per second |
| Shotgun | 150 | 15 per pellet | 5 pellets in a fan, 1 shot per second |
| Rifle | 300 | 25 | 2-shot bursts, the fastest bullets |

## Scoring and ranking

- Each zombie you kill gives points (10 small, 25 big). Points are spent on guns in the shop between levels.
- Reaching the exit ends the level. You don't have to kill anyone, but:
  - **All zombies killed** before escaping: +100.
  - **Flawless**, all zombies killed and still at 100 HP: another +200.
- After each map you type your name (kept for the next maps) and see that map's top 10: name, time and the points earned on that map. Ties on points go to the faster time.
- Rankings are saved next to the executable in `ranking1.txt` … `ranking5.txt`, one `points frames name` line per run.

## Requirements

- A C compiler and `make`
- `pkg-config`
- raylib, including its static library `libraylib.a`
  - macOS: `brew install raylib pkg-config`
  - Linux: build raylib from source, or use a package that ships `libraylib.a`

## Build and run

```sh
make          # build into build/ (build/topshooter + build/assets)
make run      # build and play
make test     # run the unit tests
make dist     # create dist/topshooter-<os>-<arch>.zip to share
make clean    # remove build/ and dist/
```

raylib is linked statically, so the zip from `make dist` runs on another machine with the same OS without raylib installed. The game loads `assets/` from the folder the executable is in, so it works no matter where it's launched from.

## Project layout

```
src/
  main.c       window, asset loading, crosshair, main loop; the only place that reads input
  config.h     all tuning numbers (speeds, sizes, health, damage)
  game.c/.h    Game struct with all state, per-frame update, collisions, levels, camera
  map.c/.h     tile map: loading, wall collisions, line of sight, doors, drawing
  player.c/.h  player movement, aiming, taking damage, drawing
  enemy.c/.h   zombie types, vision, chase/search/idle behaviour, drawing
  shoot.c/.h   pool of shots (player's and zombies')
  weapon.c/.h  the guns: damage, pellets, bursts, prices and sounds
  level.c/.h   table with each level's map file and zombie speed
  ranking.c/.h top 10 runs per map: sorting, loading and saving
  settings.c/.h resolution, fullscreen and mouse sensitivity: defaults, loading and saving
  menu.c/.h    Esc menu and the options screen
  hud.c/.h     time, health bar, level and zombie count, ranking, shop, pause and game-over screens
  draw.c/.h    drawing helpers (rotated sprite, health bar, centered text)
tests/
  test_game.c  unit tests for the game logic (no window needed)
assets/
  maps/        one text file per level
  tiles/       floor, door and crate sprites
  sounds/      gun and door sounds
               player and zombie sprites, and their license
```

Each module follows the same pattern: a struct plus `Init…`, `Update…` and `Draw…` functions.

`UpdateGame()` never reads the keyboard. It gets a `GameInput` struct, which is why the tests can play the game without a window.

## Making maps

Each level is a plain text file in `assets/maps/`, one character per 64×64 tile:

| Char | Tile |
|---|---|
| `#` | wall |
| `.` | wood floor |
| `:` | concrete floor |
| `,` | grass |
| `D` | door (closed) |
| `C` | crate |
| `P` | player start (exactly one) |
| `E` | exit (exactly one) |
| `s` | small zombie |
| `b` | big zombie |

Rules:
- Surround the map with `#`.
- Put each door between two walls.
- Keep zombies and the exit outside the first screen the player sees.
- Crates, doors and markers take the floor next to them.

`make test` checks every level file: size, border, one player start, one exit, zombies and exit starting off-screen, and every tile being reachable.

## Tuning

- General balance (speeds, health, damage, fire rate, vision, hearing range, exit bonuses): `src/config.h`
- Map file and zombie speed per level: the table in `src/level.c`
- Guns: the table in `src/weapon.c`
- Number and placement of zombies: the map files

## Credits

- Sprites: [Topdown Shooter pack by Kenney](https://kenney.nl/assets/top-down-shooter), CC0, see `assets/License.txt`
- Started from the raylib sample game *asteroids survival* by Ian Eito, Albert Martos and Ramon Santamaria (zlib/libpng license)
