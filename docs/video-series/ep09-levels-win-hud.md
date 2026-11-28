# Episode 09: Levels, win condition and HUD

**Goal:** five levels that get harder, an exit that ends each one, points and bonuses, a HUD (time, health, level, zombies left), a level banner, pause, game over and victory. 20–25 min.

## Cold open (30 s)
`[GAME]` "LEVEL 3 — FIND THE EXIT" fades out, run through a guarded room, step on the green EXIT tile. "Today it becomes a game you can win."

## Talking points

**The level table**
- `src/level.c`: one line per level with its map file and a `speedMultiplier` (0.6, 0.75, 0.9, 1.0, 1.2).
- Difficulty comes from two places: the map (how many zombies, where) and the speed. `InitEnemy` multiplies the base speed.
- `StartLevel` loads the map, puts the player at the start with full health, clears both bullet pools and spawns the zombies. Health refills every level.

**Decision: the goal changed during development, and it's worth telling the story**
- The first version: kill every zombie on the map to win. Show the first commit's README line: "clear out every zombie in each".
- What went wrong: the last zombie is hiding in some corner and you spend two minutes looking for it. Boring.
- The fix: **find the exit**. It's always guarded, so you still fight, but you choose how. Then reward the players who do more:
  - All zombies dead when you reach the exit: `CLEAR_BONUS` (+100).
  - All dead *and* still at full health: `FLAWLESS_BONUS` (+200 more).
- Lesson for viewers: play your game early, notice what's boring, change the rules. The code change was small: `CheckLevelEnd`.

**Points**
- Each kill gives the zombie's `points` (10 small, 25 big, from `STATS`), added in `HandleShootHits` when the shot kills it.
- `AddPoints` adds to both `points` (the total, spent in the shop in ep11) and `levelPoints` (this level only, for the ranking in ep10).

**Map design rules, enforced by a test**
- Surround the map with `#`. Put each door between two walls. Keep zombies and the exit outside the first screen. Every floor tile must be reachable.
- Why a test: map files are hand-made and easy to break. `TestLevelFiles` loads all five and checks:
  - exactly one `P` and one `E`,
  - the map is at least 5 screens big,
  - a solid border,
  - no zombie and no exit visible on the first screen (it uses the real `GameCamera`),
  - flood fill from the start reaches every non-wall tile (doors count as passable).
- `[DRAW]` the flood fill: a stack, four neighbours, mark as seen. Same `dx`/`dy` trick as in ep04.

**The HUD is drawn in screen space**
- After `EndMode2D()`, so it doesn't move with the camera.
- Time as `mm:ss.cc` from `levelFrames` (`FormatTime`), the HP bar, `LEVEL n/5`, `ZOMBIES LEFT` (`EnemiesAlive`), `POINTS`.
- The banner: `levelBannerFrames` counts down from 120 (2 s).
- Full-screen states: pause text, game over ("YOU DIED ON LEVEL n"), victory ("YOU BEAT ALL 5 LEVELS!"). Enter restarts.
- `DrawCenteredText` helper in `draw.c`, with `MeasureText`.

**Game flow as flags**
- `paused`, `gameOver`, `victory`, `levelComplete`. `UpdateGame` checks them at the top and returns early. Show the early-return chain. (Episode 10 adds name entry and the ranking between levels, ep11 the shop.)
- For this episode, reaching the exit goes straight to the next level. ep10 adds the screens in between.

## Build steps

1. Show all five map files. Talk through how level 5 differs from level 1 (more `b`, more buildings, the exit deep in a corner).
2. `[CODE src/level.h/.c]` `Level` and `LEVELS[]`.
3. `[CODE src/game.c:StartLevel]`, then `InitGame` calls it.
4. `[CODE src/map.c]` `E` sets `TILE_EXIT`, `map->exit`, `hasExit`; the exit isn't solid. `DrawExit`.
5. `[CODE src/game.c:CheckLevelEnd]` Death → game over. On the exit: bonuses, then the next level or victory.
6. `[CODE src/config.h]` `MAX_LEVELS`, `CLEAR_BONUS`, `FLAWLESS_BONUS`, `LEVEL_BANNER_FRAMES`, and `SMALL_ENEMY_POINTS` / `BIG_ENEMY_POINTS` (added to `STATS`). `AddPoints` in `game.c`.
7. `[CODE src/hud.c:DrawHud]` and the screens. `main.c` calls it after `DrawGame`.
8. `[TEST]` `TestLevelFiles` with `AllFloorReachable`. Break a map on purpose (wall off a room), run `make test`, read "unreachable tile (x, y)".
9. `[GAME]` Play level 1 to the exit.

## Bug moment
`[BUG]` Put a zombie two tiles from `P` in level 1. The game seems fine, but `make test` fails: "CHECK(!CheckCollisionCircleRec(enemy->position, ...))". "The test knows our design rules better than we remember them."

## Tests
- `[TEST]` `TestLevelFiles`, `TestKillGivesPoints`, `TestLevelProgression`, `TestExitWithEnemiesAliveNoBonus`, `TestClearBonus`, `TestFlawlessBonus`, `TestLevelTimerResets`, `TestDeathAndRestart`, `TestPause`.

## Recap, teaser, challenge
- A table of levels; difficulty from maps and speed.
- Change the rules when playtesting says so.
- Tests can check hand-made content, not just code.
- **Next:** a score worth bragging about: your name in a top 10 for each map.
- **Challenge:** design a level 6 and make `make test` pass with it.

## Checkpoint
`[CHECKPOINT]` `git tag ep09`
