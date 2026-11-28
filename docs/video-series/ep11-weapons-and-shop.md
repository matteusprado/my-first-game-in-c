# Episode 11: Weapons and the shop

**Goal:** three guns (pistol, shotgun, two-shot-burst rifle), each with its own sound, and a shop between levels where you spend points to buy and equip them. 20–25 min.

## Cold open (30 s)
`[GAME]` Shop screen: "[2] SHOTGUN 150" in yellow. Buy it, next level, blast a big red zombie with five pellets. Then the rifle's burst. "Three guns, zero new functions per gun."

## Talking points

**Decision: guns are data**
- `WEAPONS[]` in `weapon.c`, one entry per `WeaponId`:

  | | Price | Damage | Speed | Pellets | Spread | Fire frames | Burst |
  |---|---|---|---|---|---|---|---|
  | Pistol | 0 | 20 | 10 | 1 | 0° | 20 | 1 |
  | Shotgun | 150 | 15 ×5 | 9 | 5 | 8° | 60 | 1 |
  | Rifle | 300 | 25 | 14 | 1 | 0° | 13 | 2 (6 frames apart) |

- The firing code reads the table and has no `if (shotgun)` anywhere. A new gun is a new row.
- Same idea as `STATS` for zombies (ep07). By now it's a pattern viewers recognize: point that out.
- The pistol's numbers move out of `config.h` into this table (refactor on camera).

**Pellets and spread (the shotgun)**
- `FireVolley`: for each pellet, `angle = (p - (pellets - 1) / 2) * spread`. With 5 pellets and 8°: -16, -8, 0, 8, 16.
- `[DRAW]` the fan, centered on the aim. `Vector2Rotate(player->aim, angle * DEG2RAD)`.
- 5 pellets × 15 = 75 damage up close, much less far away because the pellets spread out. Close range is risky, so it's rewarded.

**Bursts (the rifle)**
- One trigger pull fires `burst` volleys, `burstFrames` apart. `PlayerFire` fires the first one and sets `burstLeft`. `ContinueBurst` fires the rest in later frames, **even if you let go**: that's how real burst fire works.
- Every volley alerts zombies that hear it, but `playerFired` (the sound) is set once per pull.

**Decision: match the fire rate to the sound file**
- The rifle sound already contains both shots of the burst, about 107 ms apart. 13 frames (≈216 ms) between pulls keeps every shot evenly spaced, so holding the trigger sounds like one continuous automatic.
- The shotgun sound ends with the pump; `fireFrames 60` (1 s) lets it finish before the next shot.
- Lesson: game feel is audio + timing. Tune the numbers by ear, not just by DPS.
- Each gun has its own `sound` path and `volume` in the table; `main.c` loads voices per gun (the ep06 code, now in a loop).

**The shop**
- Between levels, after the ranking: `levelCleared`. Keys 1–3 → `GameInput.buy`, Enter → next level.
- `ChooseWeapon`: not owned and affordable → pay and own it. Owned → equip it. One key does both.
- Colors tell you everything: green = equipped, white = owned, yellow = affordable, gray = too expensive.
- Points are spent; `levelPoints` (the ranking score) isn't touched by buying.
- Dying restarts from level 1 with only the pistol (`TestDeathResetsShop`), but your name is kept.

**Rebalancing**
- With better guns, the old zombies (60 / 140 HP) melted. Health doubled to 120 / 280 (`config.h`), so the pistol needs 6 / 14 hits and buying a gun matters.
- Show the diff from the git history: `git show 98fbc80 -- src/config.h`.

## Build steps

1. `[CODE src/weapon.h/.c]` `WeaponId`, `Weapon`, `WEAPONS[]`. Remove the pistol numbers from `config.h`.
2. `[CODE src/player.h]` `burstLeft`, `burstTimer`.
3. `[CODE src/game.c]` `FireVolley`, `PlayerFire`, `ContinueBurst` (called every frame before firing).
4. `[CODE src/game.h]` `weapon`, `owned[WEAPON_COUNT]`; `buy` in `GameInput`. `InitGame` owns the pistol.
5. `[CODE src/game.c:ChooseWeapon]` and the `levelCleared` branch in `UpdateGame`. `UpdateLevelComplete` now goes to the shop instead of straight to the next level.
6. `[CODE src/hud.c:DrawShopScreen]`, and `GUN: …` on the HUD.
7. `[CODE src/main.c]` `assets.gunShots[WEAPON_COUNT][SHOOT_SOUND_VOICES]`, load in a loop; keys `KEY_ONE + i`; play the equipped gun's sound.
8. `[CODE src/config.h]` Double the zombie health. Raise `MAX_SHOOTS` if needed (the shotgun uses 5 slots per shot).
9. `[GAME]` Play levels 1–2, buy the shotgun.

## Bug moment
`[BUG]` Compute the pellet angle as `p * spread`: the fan goes 0°…32°, all to one side of the crosshair. Center it with `- (pellets - 1) / 2.0f`. (Also show the integer-division version, `/ 2`, being off by half a step.)

## Tests
- `[TEST]` `TestShotgunFiresPellets`: one pull, five active bullets, at different angles.
- `[TEST]` `TestRifleBurst`: the second volley comes `burstFrames` later, even with `fire = false`.
- `[TEST]` `TestWeaponSounds`: every gun has a sound file that exists.
- `[TEST]` `TestShop`: can't buy without points, buying spends them, owning lets you re-equip for free.
- `[TEST]` `TestDeathResetsShop`.
- Update `TestHitsToKill` to the new health values (6 and 14).

## Recap, teaser, challenge
- Data-driven guns: one table, one firing function.
- Spread is centered math; bursts continue after the trigger.
- Tune timing to the sound.
- **Next:** make it work on every screen: resolutions, fullscreen, an options menu.
- **Challenge:** add a fourth gun (a sniper: 1 pellet, 100 damage, very slow fire rate) by adding only one row and one sound.

## Checkpoint
`[CHECKPOINT]` `git tag ep11`
