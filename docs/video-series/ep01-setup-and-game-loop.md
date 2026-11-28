# Episode 01: Setup, Makefile and the game loop

**Goal:** an empty 1920×1080 window that runs at 60 FPS, built with one `make run`. 15–20 min.

## Cold open (30 s)
`[GAME]` The finished game for 5 seconds, then cut to a black window. "Every game is this black window, redrawn 60 times a second. Today we build the window and the loop."

## Talking points

**What is raylib?**
- A small C library: window, input, 2D drawing, textures, sound. No editor, no scene graph.
- Its API is plain functions: `InitWindow`, `BeginDrawing`, `DrawTexture`, `IsKeyDown`.
- Show the [raylib cheatsheet](https://www.raylib.com/cheatsheet/cheatsheet.html). This page is our documentation for the whole series.

**The game loop: input → update → draw**
- `[DRAW]` A circle: read input → move everything one step → draw the frame → repeat.
- raylib's `SetTargetFPS(60)` makes `EndDrawing()` wait so each loop takes 1/60 s.

**Decision: count frames, not seconds**
- What: everything in this game is measured in frames. Speed is pixels per frame (`PLAYER_SPEED 6.0f`), timers are frame counts (`LEVEL_BANNER_FRAMES 120` = 2 s).
- Why: simple integer timers, and the same input always gives the same result. That makes the game easy to test (episode 2).
- What we didn't do: delta time (`GetFrameTime()`). It handles slow computers better, but every speed becomes `speed * dt` and tests get fiddly. For a small 2D game that easily hits 60 FPS, frames are fine.
- Be honest: on a 30 FPS machine the game runs at half speed. Mention it as a trade-off.

**Decision: link raylib statically**
- What: the Makefile links `libraylib.a`, not the shared library.
- Why: the game we ship in episode 13 runs on a friend's machine without them installing raylib.

**Decision: load assets relative to the executable**
- `ChangeDirectory(GetApplicationDirectory())` at startup.
- Why: double-clicking the binary from Finder starts it in your home folder, so `assets/player.png` wouldn't be found.

## Build steps

1. `[TERM]` Install: `brew install raylib pkg-config` (macOS). On Linux, build raylib from source so you get `libraylib.a`.
2. `[TERM]` `pkg-config --cflags --libs raylib`: show what it prints, and why we use it instead of hard-coding paths.
3. Create the folders: `src/`, `assets/` (copy in the Kenney sprites, maps come later), `tests/`.
4. `[CODE Makefile]` Write it piece by piece:
   - `CFLAGS := -std=c99 -Wall -Wextra -O2 $(shell pkg-config --cflags raylib)`. Explain each flag; `-Wall -Wextra` catches real bugs.
   - `RAYLIB_LIB` from `pkg-config --variable=libdir raylib`, and the macOS frameworks vs Linux libs (`uname -s`).
   - `SRC := $(wildcard src/*.c)` so new files need no Makefile edits.
   - Object files in `build/obj/`. Every `.o` depends on every header: slower rebuilds, but no stale-header bugs. Fine at this size.
   - `build/assets` copies `assets/` next to the binary.
   - `run` and `clean` targets. (`test` comes in ep02, `dist` in ep13.)
5. `[CODE compile_flags.txt]` Three lines so clangd (editor autocomplete) finds raylib's headers.
6. `[CODE src/config.h]` Start it with `SCREEN_WIDTH 1920`, `SCREEN_HEIGHT 1080`, `TARGET_FPS 60`. "Every number we tune goes in this file."
7. `[CODE src/main.c:main]` The skeleton:
   ```c
   InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "top-down shooter");
   InitAudioDevice();
   SetTargetFPS(TARGET_FPS);
   ChangeDirectory(GetApplicationDirectory());

   while (!WindowShouldClose()) {
     BeginDrawing();
     ClearBackground(BLACK);
     DrawText("hello", 10, 10, 20, WHITE);
     EndDrawing();
   }
   CloseAudioDevice();
   CloseWindow();
   ```
8. `[TERM]` `make run`. Window appears. `DrawFPS(10, 10)` for a moment to prove the 60.
9. Add a `.gitignore` for `build/` and `dist/`.

## Bug moment
`[BUG]` Load a texture (`assets/player.png`) without `ChangeDirectory`, then run the binary from another folder: `cd /tmp && ~/…/build/topshooter`. raylib logs "failed to load". Add `ChangeDirectory(GetApplicationDirectory())` and it works.

## Recap, teaser, challenge
- raylib gives us a window and a loop. The loop is input → update → draw, 60 times a second.
- We count time in frames, and we know the trade-off.
- The Makefile picks up every `.c` file and links raylib statically.
- **Next:** before any gameplay, we decide how the code is organized, so we can test the game without a window.
- **Challenge:** draw a circle that moves with the arrow keys using `IsKeyDown` and `DrawCircleV`.

## Checkpoint
`[CHECKPOINT]` `git tag ep01`
