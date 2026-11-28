# Episode 06: Shooting and sound

**Goal:** hold the left mouse button to fire a pistol at a fixed rate. Bullets fly from the gun barrel and stop at walls, and every shot makes a sound, even when shots overlap. 15–20 min.

## Cold open (30 s)
`[GAME]` Spray bullets at a wall, then down a long corridor. "Thirty-two bullets, zero mallocs."

## Talking points

**The `Shoot` struct**
- `position`, `speed` (a velocity vector), `damage`, `active`.
- The name: it's `Shoot` in the code because the project grew from raylib's asteroids example, which called it that. Keep it, and mention it with a smile.

**Decision: a fixed pool, no malloc**
- What: `Shoot shoots[MAX_SHOOTS]` (32) lives inside `Game`. `FireShoot` finds the first slot with `active == false` and fills it. A bullet that hits a wall just sets `active = false`.
- Why: no allocation, no freeing, no leaks, and resetting a level is a loop. The maximum is a tuning number.
- What if all 32 are in use? `FireShoot` returns false and nothing fires. With 32 slots, you'll never notice.
- The same functions work for the player's and the enemies' bullets: they take `(shoots, count)`. Enemies get their own pool in ep08.

**Where bullets come from**
- `PlayerGunTip`: `position + aim * (PLAYER_RADIUS + 8)`. From the barrel, not the middle of the body.

**Fire rate: a cooldown in frames**
- `player->fireCooldown` counts down in `UpdatePlayer`. Firing sets it to the gun's `fireFrames` (pistol: 20 frames = 3 shots per second).
- The input is `IsMouseButtonDown` (held), not `Pressed`: the gun decides the rate, not how fast you click.

**Bullets and walls**
- `UpdateShoots` moves each active bullet by its speed and deactivates it on a solid tile. Outside the map counts as solid, so bullets never fly forever.

**Sound: why one `Sound` isn't enough**
- `PlaySound` on a sound that's already playing restarts it. Fast shots cut each other off.
- `LoadSoundAlias` makes extra voices that share the same audio data. `PlayGunSound` plays them in turn (`next = (next + 1) % SHOOT_SOUND_VOICES`). 8 voices, so 8 shots can ring at once.
- Same event pattern as doors: `UpdateGame` sets `game->playerFired`, `main.c` plays the sound.
- Unload the aliases before the original sound, because they share its data.

## Build steps

1. `[CODE src/config.h]` `MAX_SHOOTS 32`, `SHOOT_RADIUS 3.0f`, `SHOOT_SOUND_VOICES 8`. For now also a pistol speed (10), damage (20) and fire rate (20 frames). In ep11 these move into the weapons table.
2. `[CODE src/shoot.h/.c]` `ClearShoots`, `FireShoot`, `UpdateShoots`, `DrawShoots`.
3. `[CODE src/player.c]` `fireCooldown` and `PlayerGunTip`.
4. `[CODE src/game.c]` `PlayerFire`: return false while cooling down, otherwise fire and reset the cooldown. In `UpdateGame`: `if (input.fire && PlayerFire(game)) game->playerFired = true;`, then `UpdateShoots`.
5. `[CODE src/game.c:DrawGame]` `DrawShoots(game->shoots, MAX_SHOOTS, BLACK)` between the map and the player.
6. `[CODE src/main.c]` `LoadGunSound`, `UnloadGunSound`, `PlayGunSound`. Show the `IsSoundValid` check: a missing sound file makes the gun silent instead of crashing.
7. `[GAME]` Fire away.

## Bug moment
`[BUG]` Play one `Sound` with `PlaySound` on every shot, and lower the cooldown to 5 frames. You only hear the first few milliseconds of each shot. Switch to the voices.

## Tests
- `[TEST]` `TestShootPool`: fill all `MAX_SHOOTS` slots, check the next `FireShoot` returns false, deactivate one, check firing works again.
- `[TEST]` `TestShotStopsAtWall`: fire at the pillar in the test map, run frames, check the bullet becomes inactive at the wall and never passes it.

## Recap, teaser, challenge
- A fixed array plus an `active` flag is a simple, fast object pool.
- Cooldowns are counters in frames.
- Sound aliases let one sound overlap itself.
- **Next:** something to shoot at. Zombies with vision cones.
- **Challenge:** add a muzzle flash: a small yellow circle at the gun tip for 3 frames after each shot.

## Checkpoint
`[CHECKPOINT]` `git tag ep06`
