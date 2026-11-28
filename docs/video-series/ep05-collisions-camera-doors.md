# Episode 05: Collisions, camera and doors

**Goal:** the player can't walk through walls but slides along them, the camera follows without showing outside the map, and doors open when you walk into them. 20–25 min.

## Cold open (30 s)
`[GAME]` Hold W+D against a wall: the player slides along it smoothly. Walk into a door, it opens with a sound. "Three small functions make the world feel solid."

## Talking points

**The player is a circle, walls are squares**
- `PLAYER_RADIUS 16`. A circle is the simplest shape that can turn without changing its hitbox.
- raylib gives us `CheckCollisionCircleRec`. `CircleTouchesTile` checks only the few tiles around the circle's bounding box, not the whole map.
- `IsSolid(tile)`: walls, crates and closed doors. One function decides, so shots and vision (later) agree with movement.
- Outside the map counts as wall (`TileAtCell`). That's an easy way to never read out of bounds.

**Decision: move one axis at a time**
- `MoveCircle`: try moving in x. If it hits, don't. Then try y separately.
- `[DRAW]` Pushing diagonally into a wall: the x move is blocked, the y move isn't. That's the slide.
- What we didn't do: proper collision response (push out along the normal). One-axis-at-a-time gets 95% of the feel with 10 lines.
- Limit: very fast objects can skip through thin walls. Ours move at most 14 px per frame against 64 px tiles, so it can't happen.

**The camera: raylib's `Camera2D`**
- `target` = the world point to look at, `offset` = where that point appears on screen (the middle).
- Everything drawn between `BeginMode2D(camera)` and `EndMode2D()` is moved by the camera.
- Clamp the target so the view never shows outside the map. If the map is smaller than the screen, center it.
- The mouse is in screen pixels, the game needs world coordinates: `GetScreenToWorld2D(mouse, camera)` in `ReadInput`. So `ReadInput` now needs the camera, and `GameCamera(game, frame)` is a function both `main.c` and `DrawGame` call.

**Decision: round the camera target to whole pixels**
- `[BUG]` Without it, thin dark lines flicker between tiles while you walk (shown below).
- Why: at a fractional position, the GPU samples the edge of two tiles and blends in the background.

**Doors**
- Walking into a closed door turns it into `TILE_DOOR_OPEN` for the rest of the level.
- The check uses `PLAYER_RADIUS + PLAYER_SPEED + 1`, a bit more than the radius. Why: the wall collision stops the player *before* touching the door, so a check at exactly the radius would never fire.
- `OpenDoorsTouching` returns true when it opened one, `UpdateGame` sets `game->doorOpened`, and `main.c` plays the sound. The logic never plays sounds itself (same rule as input in ep02).

## Build steps

1. `[CODE src/map.c]` `IsSolid`, `GetTileAt`, `TileAtCell`, `CellRect`, `CircleTouchesTile`.
2. `[CODE src/map.c:MoveCircle]` One combined move first (bug moment), then the per-axis version:
   ```c
   Vector2 next = {position->x + delta.x, position->y};
   if (!CircleTouchesTile(map, next, radius, IsSolid))
     *position = next;
   next = (Vector2){position->x, position->y + delta.y};
   if (!CircleTouchesTile(map, next, radius, IsSolid))
     *position = next;
   ```
3. `[CODE src/player.c:UpdatePlayer]` Replace the plain add with `MoveCircle(map, &player->position, velocity, PLAYER_RADIUS)`.
4. `[CODE src/game.c:GameCamera]` Follow, clamp, round. For now `zoom = 1`; ep12 adds the zoom for other resolutions.
5. `[CODE src/game.c:DrawGame]` `BeginMode2D`, compute the `view` rectangle, `DrawMap(&game->map, assets.tiles, view)`, `DrawPlayer`, `EndMode2D`.
6. `[CODE src/main.c:ReadInput]` `input.mouse = GetScreenToWorld2D(GetMousePosition(), GameCamera(...))`.
7. `[CODE src/map.c:OpenDoorsTouching]`, then the call in `UpdateGame` and `PlaySound(assets.doorOpen)` in `main.c`.
8. `[GAME]` Walk the whole of level 1.

## Bug moments
1. `[BUG]` Move both axes at once: the player sticks to walls when moving diagonally. Switch to per-axis.
2. `[BUG]` Remove `roundf` from the camera target, walk slowly over the floor, zoom the recording in on the seams.
3. `[BUG]` Use `PLAYER_RADIUS` alone for doors: nothing opens. Explain the `+ PLAYER_SPEED + 1`.

## Tests
- `[TEST]` `TestPlayerBlockedByWalls`: walk into the pillar in the test map for many frames; the player stays outside it.
- `[TEST]` `TestPlayerOpensDoor`: put the player next to the door, move into it, check the tile is `TILE_DOOR_OPEN` and `doorOpened` was set.

## Recap, teaser, challenge
- Circle vs tiles, one axis at a time, gives sliding for free.
- `Camera2D` + clamping + whole pixels.
- Logic reports events (`doorOpened`), `main.c` turns them into sounds.
- **Next:** guns. A pool of bullets, and sounds that overlap.
- **Challenge:** make doors close again 5 seconds after you walk through them. (Careful: what if you're standing in the doorway?)

## Checkpoint
`[CHECKPOINT]` `git tag ep05`
