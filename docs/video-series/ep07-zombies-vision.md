# Episode 07: Zombies I — stats and vision

**Goal:** zombies spawn from the map file, look around, show a vision cone that stops at walls, and die when shot. 20–25 min.

## Cold open (30 s)
`[GAME]` A zombie in a room, its yellow cone sweeping left and right and cut off by a doorway. "How do you draw what a zombie can see? You shoot 25 invisible lines."

## Talking points

**Two kinds of zombie, one struct**
- `Enemy` has `type`, `position`, `health`, `speed`, `rotation`, `active`… and `state` (used next episode).
- All zombies are the same size (`ENEMY_RADIUS 18`). Big ones are tougher, slower and hit harder, and get a red tint. Same sprite, so no extra art.

**Decision: stats in a table, not in if/else**
- `STATS[]` in `enemy.c`, indexed by type with designated initializers:
  ```c
  static const EnemyStats STATS[] = {
      [ENEMY_BIG] = {BIG_ENEMY_HEALTH, BIG_ENEMY_SPEED, ...},
      [ENEMY_SMALL] = {SMALL_ENEMY_HEALTH, SMALL_ENEMY_SPEED, ...},
  };
  ```
- Why: adding a third type is one line in the table, not a hunt through every `if`. The numbers themselves stay in `config.h`.
- Values today: small 120 HP / speed 2.5, big 280 HP / speed 1.5. With 20-damage pistol shots that's 6 and 14 hits. (Explain these got doubled when guns were added in ep11. Start with them already doubled, or start at 60/140 and change them in ep11 on camera.)

**Spawns come from the map**
- `s` and `b` in the text file call `AddSpawn`. `StartLevel` turns each spawn into an `InitEnemy`.
- Every zombie faces a random side and starts its idle timer at a random value, so they don't all look around in sync. Show it in sync first: it looks robotic.

**Can the zombie see a point? Three checks** (`EnemyCanSee`)
1. Close enough: distance ≤ `VISION_RANGE` (320 px).
2. Inside the cone: the angle to the target is within `VISION_HALF_ANGLE` (35°) of where it faces. Use `AngleDifference` with `Wrap(a - b, -180, 180)`. `[DRAW]` why 350° and 10° are only 20° apart.
3. Nothing solid in between: `HasLineOfSight` walks along the line every 8 px and checks `IsSolid`.
- Cheapest check first: the distance check skips the other two most of the time.

**Drawing the cone: ray casting**
- `[DRAW]` 24 rays fanned across the 70° cone. `CastRay` walks each ray in 4 px steps until it hits a solid tile or reaches the range. The end points, plus the zombie's position, make 24 triangles.
- `VISION_RAYS` is a tuning number: more rays, smoother cone, slower.
- Color by state: yellow, red, orange (`VISION_COLORS[]`, another table). Only yellow is used today.
- Triangle winding: raylib wants counter-clockwise points, which is why it's `points[i + 1], points[i]`. Show a cone that doesn't draw at all with the wrong order.

**Idle behaviour**
- Stand still and look `±IDLE_LOOK_ANGLE` (45°) around `baseRotation`, following a sine wave.

**Getting shot**
- `HandleShootHits`: circle vs circle for every active bullet and living zombie. A bullet hits at most one zombie. `DamageEnemy`, and at 0 HP the zombie becomes inactive.
- `DrawHealthBar` above each zombie (in `draw.c`, reused later).

## Build steps

1. `[CODE src/config.h]` Enemy section: radius, health, speed, vision range, half angle, rays, idle look.
2. `[CODE src/enemy.h]` `EnemyType`, `EnemyState` (all three values now, used next episode), `Enemy`.
3. `[CODE src/enemy.c]` `STATS`, `InitEnemy`, `AngleTo`, `AngleDifference`, `EnemyCanSee`.
4. `[CODE src/map.c]` `HasLineOfSight`, `CastRay`, `AddSpawn`, and the `s` / `b` cases in the parser.
5. `[CODE src/enemy.c]` `UpdateEnemy` with only the `ENEMY_IDLE` case, `DrawEnemyVision`, `DrawEnemy`, `DamageEnemy`.
6. `[CODE src/game.c]` `enemies[MAX_ENEMIES]` + `enemyCount`; spawn them; update and draw them (cones first, then bullets, then bodies, so cones are under everything); `HandleShootHits`.
7. `[GAME]` Walk into a cone: nothing happens yet. "They see you. They just don't care. Yet."

## Bug moment
`[BUG]` Compare angles without wrapping. A zombie facing right (0°) fails to see a player at -10° that is clearly in front of it, because `350 - 0 = 350`. Add `Wrap`.

## Tests
- `[TEST]` `TestVision`: a zombie facing right sees a point in front, not one behind it, not one beyond the range, and not one behind the pillar.
- `[TEST]` `TestEnemiesSameSize` and `TestHitsToKill`: the radius is the same for both types; small and big die after the expected number of pistol shots.
- `[TEST]` `TestShotHitsEnemy`: a bullet fired at a zombie lowers its health and is used up.

## Recap, teaser, challenge
- Stats in a table keyed by enum.
- Vision = distance, angle, line of sight, cheapest first.
- The cone is a fan of rays.
- **Next:** the brain. Chase, search, give up, and hearing gunshots.
- **Challenge:** give big zombies a narrower but longer cone.

## Checkpoint
`[CHECKPOINT]` `git tag ep07`
