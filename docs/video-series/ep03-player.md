# Episode 03: The player

**Goal:** a soldier sprite that walks with WASD at the same speed in every direction and always faces the mouse. 15–20 min.

## Cold open (30 s)
`[GAME]` Walk in circles while the gun follows the cursor. "Two lines of vector math and one tricky sprite detail. Let's do it."

## Talking points

**The player struct** (`src/player.h`)
- `position`, `aim` (a normalized direction), `health`. More fields arrive later (invincibility in ep08, fire cooldown in ep06, bursts in ep11).
- Raylib's `Vector2` and `raymath.h`: `Vector2Add`, `Vector2Scale`, `Vector2Normalize`. Show the header briefly.

**Movement: direction × speed**
- `GameInput.move` is the raw WASD direction: x and y are -1, 0 or 1.
- Normalize it, then scale by `PLAYER_SPEED` (6 px per frame = 360 px per second).
- `[DRAW]` Right + up = (1, -1), length √2 ≈ 1.41. Without normalizing, diagonals are 41% faster.

**Aiming: from the player to the mouse**
- `aim = normalize(mouse - position)`. Rotation for drawing = `atan2f(aim.y, aim.x) * RAD2DEG`.
- Note: the mouse position must be in **world** coordinates. Today world = screen. In ep05 the camera moves, and `main.c` converts with `GetScreenToWorld2D`.

**Decision: the sprite rotates around the body, not the image center**
- `[DRAW]` The Kenney sprite faces right and the gun sticks out. The image center is in front of the body.
- Rotating around the center makes the soldier orbit around the cursor. `SPRITE_ORIGIN = {17, 21.5f}` is the middle of the body, measured in an image editor.
- Show measuring it in Preview / GIMP.

**A helper for every rotated sprite** (`src/draw.c:DrawSpriteRotated`)
- Wraps `DrawTexturePro`: source rect, destination rect, origin, rotation, tint. Zombies reuse it in ep07 with a scale.
- The origin gets scaled along with the sprite: `Vector2Scale(origin, scale)`.

## Build steps

1. `[CODE src/config.h]` `PLAYER_SPEED 6.0f`, `PLAYER_RADIUS 16.0f`, `PLAYER_MAX_HEALTH 100.0f`.
2. `[CODE src/player.h]` The `Player` struct, `InitPlayer`, `UpdatePlayer`, `DrawPlayer`.
3. `[CODE src/player.c:UpdatePlayer]` Start without normalizing (see the bug moment), then:
   ```c
   Vector2 velocity = Vector2Scale(Vector2Normalize(move), PLAYER_SPEED);
   player->position = Vector2Add(player->position, velocity);
   player->aim = Vector2Normalize(Vector2Subtract(target, player->position));
   ```
   (In ep05 the second line becomes `MoveCircle(...)`.)
4. Mention that `Vector2Normalize` of (0, 0) returns (0, 0) in raymath, so standing still is safe.
5. `[CODE src/draw.c:DrawSpriteRotated]` and `[CODE src/player.c:DrawPlayer]`.
6. `[CODE src/game.h]` Add `Player player` to `Game`, and `Vector2 mouse` to `GameInput`. `InitGame` places the player in the middle of the screen.
7. `[CODE src/main.c]` Load `assets/player.png` into `Assets`, read the mouse into `input.mouse`, unload the texture at the end.
8. `[GAME]` Walk and aim.

## Bug moment
`[BUG]` Skip `Vector2Normalize`. Draw a debug line showing the distance moved in 1 second. Walk right, then diagonally: the diagonal line is longer. Add the normalize.

Second, quick: `[BUG]` use the image center as the origin and spin the mouse around the player. The soldier swings around. Fix with `SPRITE_ORIGIN`.

## Tests
- `[TEST]` `TestDiagonalMoveIsNotFaster`: one frame with `move = {1, -1}`, check the distance moved equals `PLAYER_SPEED` (within 0.001, because floats).

## Recap, teaser, challenge
- Normalize the input direction, then multiply by speed.
- `atan2f` turns a direction into an angle.
- Rotate sprites around the point that should stay still.
- **Next:** a real level, loaded from a text file.
- **Challenge:** add a sprint key that doubles the speed while Shift is held. Where should the key be read? (Answer: `main.c`, into `GameInput`.)

## Checkpoint
`[CHECKPOINT]` `git tag ep03`
