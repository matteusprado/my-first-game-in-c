# Episode 08: Zombies II — the AI state machine

**Goal:** zombies that spot you, chase and shoot, lose you and search where they last saw you, give up when stuck, and come running when they hear a gunshot. The player can now get hurt. 25 min.

## Cold open (30 s)
`[GAME]` A zombie goes yellow → red (chasing, shooting) → you duck behind a wall → orange (walking to where you were) → it looks around and goes back to yellow. "Three states, one switch statement."

## Talking points

**Decision: a finite state machine**
- `[DRAW]` Three boxes and the arrows between them:
  - IDLE → CHASE: it sees you.
  - CHASE → SEARCH: it loses sight of you.
  - SEARCH → CHASE: it sees you again.
  - SEARCH → IDLE: it reached the spot, or has been stuck for `SEARCH_GIVE_UP_FRAMES` (180 = 3 s).
  - IDLE → SEARCH: it got shot, or heard a gunshot.
- Why: each state is a few lines, and the cone color shows the state, so players can read the AI. That's good game design *and* free debugging.
- What we didn't do: pathfinding (A*). Zombies walk straight at their target and slide along walls with `MoveCircle`. Sometimes they get stuck, and the give-up timer covers that. Mention A* as the viewer challenge.

**`UpdateEnemy` in two halves**
1. Decide the state: can it see the player? If so, CHASE and remember `lastSeen`. If it was chasing and can't see, switch to SEARCH.
2. Act on the state: a `switch` on CHASE / SEARCH / IDLE.

**Chasing and shooting**
- `MoveTowards` steps toward the target without overshooting (`fminf(speed, distance)`) and turns to face it.
- Reaction time: on first sight `fireCooldown = ENEMY_REACTION_FRAMES` (30 = half a second). Without it, a zombie shoots the instant you round a corner and it feels unfair.
- `UpdateEnemy` returns true when it fires. `game.c` creates the bullet in `enemyShoots`, a separate pool. The enemy doesn't know about pools (same idea as the input struct).
- `ENEMY_SHOOT_SPEED 6` is slower than your 10: you can dodge. Orange bullets.
- Fire rate per type: small every 60 frames (1 s), big every 30 frames (0.5 s), from `STATS`.

**Searching and getting stuck**
- Each frame, compare the distance to `lastSeen` before and after moving. If it didn't get closer, count `stuckFrames`. Past 180, give up and go idle facing where it stopped.

**Hearing**
- `EnemyHearsShot`: within `HEARING_RANGE` (480 px), or half that if a wall is in the way ("muffled").
- `AlertEnemiesThatHear` runs on every shot you fire. Firing is now a decision: it gives your position away.
- `AlertEnemy` does nothing to a zombie that's already chasing, and otherwise sends it searching toward the sound.
- A bullet hitting a zombie alerts it too, so you can't snipe a zombie from outside its cone.

**The player gets hurt**
- Contact damage (walking into a zombie) and bullet damage, per type, from `STATS`.
- `HurtPlayer` + `invincibleFrames`: after a hit you can't be hurt for `PLAYER_INVINCIBLE_FRAMES` (120 frames = 2 s), and you blink (`invincibleFrames / 5 % 2`). Without this, touching a zombie drains 10 HP every frame, so 100 HP lasts 10 frames.
- Death → `gameOver`. The proper screen comes in ep09; for now show "GAME OVER" text and restart with Enter.

**Order inside `UpdateGame` matters**
- Player moves → player fires → player bullets move and hit → zombies think and fire → zombie bullets move and hit → contacts → check the end. Show the function top to bottom.

## Build steps

1. `[CODE src/config.h]` Enemy shots, reaction frames, hearing range, give-up frames; per-type contact/shot damage and fire frames; `PLAYER_INVINCIBLE_FRAMES`.
2. `[CODE src/enemy.c:UpdateEnemy]` The two halves; `MoveTowards`; CHASE and SEARCH cases.
3. `[CODE src/enemy.c]` `EnemyGunTip`, `EnemyHearsShot`, `AlertEnemy`.
4. `[CODE src/game.c]` `enemyShoots[MAX_ENEMY_SHOOTS]`, `EnemyFire`, `HandleEnemyShootHits`, `HandleEnemyContacts`, `AlertEnemiesThatHear`, alert in `HandleShootHits`.
5. `[CODE src/player.c]` `HurtPlayer`, the invincibility countdown, blinking in `DrawPlayer`.
6. `[CODE src/main.c]` `game.enemyFired` → play the pistol sound (enemies carry pistols).
7. `[GAME]` Play level 1 for real for the first time. Die at least once on camera.

## Bug moment
`[BUG]` Leave out the invincibility frames. Touch a zombie: dead in a sixth of a second. Add them back.

## Tests
- `[TEST]` `TestIdleEnemyStandsStill`
- `[TEST]` `TestEnemyChasesThenSearches`: in view → CHASE; player teleported behind the pillar → SEARCH, walking to `lastSeen`.
- `[TEST]` `TestEnemyShootsWhenChasing`: no shot during the reaction time, then shots at its fire rate.
- `[TEST]` `TestHearing` and `TestGunshotAlertsEnemiesThatHear`: full range in the open, half through a wall.
- `[TEST]` `TestShotAlertsEnemy`, `TestContactDamage`, `TestEnemyShotHurtsPlayer`.

## Recap, teaser, challenge
- A state machine is an enum plus a switch, and the cone color shows the state.
- Reaction time and slower enemy bullets make it fair.
- Gunshots are information the AI can use.
- **Next:** five levels, an exit, a HUD and a reason to keep playing.
- **Challenge:** replace straight-line chasing with A* on the tile grid.

## Checkpoint
`[CHECKPOINT]` `git tag ep08`
