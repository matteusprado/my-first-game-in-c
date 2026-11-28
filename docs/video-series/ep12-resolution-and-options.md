# Episode 12: Resolution, fullscreen and the options menu

**Goal:** the game fills any screen (16:9, 16:10, ultrawide) without stretching or black bars, never shows more of the map than it was designed for, and an Esc menu lets you change resolution, fullscreen and mouse sensitivity, saved to `settings.txt`. 25 min.

## Cold open (30 s)
`[GAME]` Esc → Options → change resolution from 1920×1080 to 1280×720 → Apply. The game looks the same, just softer. Switch to windowed and back. "The hardest part of this episode is a single `fmaxf`."

## Talking points

**Decision: draw into a picture, then fit the picture to the window**
- `[DRAW]` game → `RenderTexture2D frame` at the chosen resolution → scaled onto the window.
- `BeginTextureMode(frame)` … draw everything … `EndTextureMode()`, then `DrawTexturePro(frame.texture, …)` inside `BeginDrawing`.
- Why: a lower resolution renders fewer pixels (faster on old machines), and the window can be any size.
- `GameArea` fits the picture into the window (`fminf` of the two scales, centered). With the borderless fullscreen at the picture's size it fills exactly.
- `TEXTURE_FILTER_BILINEAR` so scaling looks smooth.

**Decision: zoom with `fmaxf` — fill the screen, never see more**
- `[DRAW]` the 1920×1080 "design area" vs a 16:10 and a 21:9 picture.
- `zoom = fmaxf(frame.x / SCREEN_WIDTH, frame.y / SCREEN_HEIGHT)`. The larger scale fills the picture; the other axis gets cropped a little.
- Why: with `fminf` an ultrawide player would see more of the map, and zombies' vision cones, than everyone else. That's an unfair advantage, and it breaks the "zombies start off-screen" rule from ep09.
- What we didn't do: black bars (wasted screen) or stretching (ugly).
- `TestCameraFillsWithoutShowingMore` checks it for several resolutions.

**The HUD and menu have their own camera**
- They're laid out for a screen `SCREEN_HEIGHT` (1080) tall. A `Camera2D` with `zoom = frame.y / SCREEN_HEIGHT` scales them. `DrawHud(game, width)` gets the width in those units, so centered text stays centered on any shape.

**A crosshair instead of the system cursor**
- `DisableCursor()` hides and locks the mouse. We move our own crosshair with `GetMouseDelta() * sensitivity`, clamped to the picture.
- Why: the system cursor can leave the window in windowed mode, and its speed can't be tuned in-game.
- Convert window pixels to picture pixels: `frameSize.x / area.width`.
- Then `ReadInput` converts the crosshair to world coordinates with `GetScreenToWorld2D` (ep05).

**Esc opens a menu, not quit**
- `SetExitKey(KEY_NULL)` so Esc doesn't close the game. The close button still does.
- The menu doesn't read the keyboard either: `MenuInput` (up, down, left, right, confirm, back) + `UpdateMenu` returns a `MenuAction` (`RESUME`, `APPLY`, `QUIT`). Same pattern as ep02, so it's tested the same way.

**Decision: pending vs saved settings**
- The options screen edits `menu->pending`. **Apply** copies it to `saved` and `main.c` applies it. **Back** or Esc throws `pending` away.
- Why: changing the resolution while scrolling through the list would flicker the window on every key press.

**What resolutions to offer**
- `AvailableResolutions`: common sizes that fit the monitor, plus the monitor's own size in order. Never offer one bigger than the screen.
- `ApplySettings`: toggle borderless fullscreen if needed; in windowed mode size the window and center it on the monitor; recreate the render texture.

**Settings file**
- `width 1920`, `height 1080`, `fullscreen 1`, `sensitivity 1.00`, one per line.
- Start from `DefaultSettings` (fullscreen at monitor size, sensitivity 1); every valid line overrides one value; broken lines are ignored; sensitivity is clamped (`ClampSensitivity`, which also catches NaN with `!(x >= min)`).
- Delete the file to reset. That's in the README for players.

## Build steps

1. `[CODE src/main.c]` `RenderTexture2D frame`, `GameArea`, draw into the frame, then draw the frame. (Bug moment below.)
2. `[CODE src/game.c:GameCamera]` Add the zoom and clamp with the zoomed half-size.
3. `[CODE src/main.c]` The UI camera around `DrawHud`.
4. `[CODE src/main.c:DrawCrosshair]`, `DisableCursor`, the crosshair update with `GetMouseDelta`.
5. `[CODE src/settings.h/.c]` `Settings`, `Resolution`, `DefaultSettings`, `LoadSettings`, `SaveSettings`, `ClampSensitivity`, `AvailableResolutions`.
6. `[CODE src/menu.h/.c]` `Menu`, `MenuInput`, `OpenMenu`, `UpdateMenu` (rows wrap around with `%`), `ChangeOption`, `DrawMenu`.
7. `[CODE src/main.c]` `SetExitKey(KEY_NULL)`, the `menu.open` branch, `ApplySettings`, `ReadMenuInput`, `EnableCursor` while the menu is open.
8. `[GAME]` Try every resolution, windowed and fullscreen. If you can, record on a 16:10 laptop and show the crop.

## Bug moment
`[BUG]` Draw the render texture with a normal source rectangle: the whole game is upside down. Render textures are stored flipped (OpenGL's origin is bottom-left), so the source height is negative: `(Rectangle){0, 0, frameSize.x, -frameSize.y}`.

Second: `[BUG]` use `fminf` in `GameCamera` and show the 21:9 picture showing extra map. Then `make test` → `TestLevelFiles` still passes (it uses 16:9), but `TestCameraFillsWithoutShowingMore` fails.

## Tests
- `[TEST]` `TestCameraFillsWithoutShowingMore`
- `[TEST]` `TestSettingsSaveLoad`: round trip, broken lines keep defaults, sensitivity clamped.
- `[TEST]` `TestAvailableResolutions`: nothing bigger than the monitor, the monitor's size included, sorted.
- `[TEST]` `TestMenuNavigation`: rows wrap, Back discards, Apply returns `MENU_APPLY` with the new settings.

## Recap, teaser, challenge
- Render to a texture, fit it to the window.
- `fmaxf` zoom: fill the screen, keep it fair.
- Pending vs saved makes menus feel solid.
- **Next:** ship it. One command, one zip.
- **Challenge:** add a volume option (`SetMasterVolume`) to the options screen and the settings file.

## Checkpoint
`[CHECKPOINT]` `git tag ep12`
