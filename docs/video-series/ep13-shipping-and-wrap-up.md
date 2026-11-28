# Episode 13: Shipping and wrap-up

**Goal:** `make dist` makes a zip that runs on another computer with the same OS, without raylib installed. Then a look back at the whole project, and what to build next. 15 min.

## Cold open (30 s)
`[TERM]` `make dist` → "Created dist/topshooter-darwin-arm64.zip". Cut to a second laptop (or a fresh user account): unzip, double-click, the game runs. "A game nobody can play isn't finished."

## Talking points

**What's in the zip**
- `topshooter` (the binary), `assets/`, `README.md`. Nothing else.
- Static linking from ep01 is why this works: `otool -L build/topshooter` (macOS) or `ldd build/topshooter` (Linux) shows no `libraylib`. Show it.
- Assets load relative to the executable (`ChangeDirectory(GetApplicationDirectory())`, ep01), so it works from any folder.
- Rankings and settings are written next to the binary, so each copy of the game has its own.

**The `dist` target**
- `DIST_NAME := $(NAME)-$(uname -s)-$(uname -m)`, lower-cased: `topshooter-darwin-arm64`. The name says which machines it runs on.
- Builds first (`dist: all`), copies into a folder, zips it.
- One zip per OS/CPU. Building for Windows is a different toolchain, so that's a challenge for viewers.

**macOS gotcha**
- An unsigned app downloaded from the internet gets blocked by Gatekeeper. Players right-click → Open the first time, or run `xattr -d com.apple.quarantine topshooter`. Put that in the README and the video description.

**The README is the player's manual**
- Walk through it: the cone colors, controls, options, zombie stats, scoring, how to make maps, where to tune numbers. Written for players *and* modders.
- Keep it true. While making this series, the README's zombie table was still showing the old health and fire rates long after the code had changed. Tell that story and say "tests stop code from rotting, but nothing checks prose". Reread the README every time you change `config.h`.

**Final test run**
- `[TERM]` `make clean && make test`: every test from the series, all passing. Scroll through the list of test names: it reads like a feature list.

**Retrospective** `[CAM]`
- What worked:
  - `GameInput` from ep02. It made 39 tests possible, and the menu reused the idea.
  - Tables for data (`STATS`, `WEAPONS`, `LEVELS`, `VISION_COLORS`).
  - Text files for levels, rankings and settings: easy to read, edit and debug.
  - Fixed arrays everywhere, no malloc.
  - Playtesting changed the goal of the game (ep09). Don't be afraid to change the rules.
- What I'd change:
  - Counting frames instead of using delta time (ep01): fine at 60 FPS, but the game runs slower on a machine that can't keep up.
  - Zombies walk in straight lines; real pathfinding would make SEARCH smarter.
  - `Game` has grown a lot of boolean flags for the flow (`levelComplete`, `nameSubmitted`, `levelCleared`, `gameOver`, `victory`). An enum of screens would be clearer. A good refactor exercise.

**Where to go next (viewer challenges)**
- A third zombie type (fast and fragile), a row in `STATS`.
- A* pathfinding for SEARCH.
- Gamepad support: only `main.c:ReadInput` changes. That's the payoff of ep02.
- A level editor inside the game that writes the `.txt` format.
- A Windows build, or a web build with raylib + emscripten.

**Outro** `[CAM]`
- Thank viewers, point to the tags (`ep01` … `ep13`), ask them to post their own levels and mods in the comments.

## Build steps

1. `[CODE Makefile]` Add `DIST_NAME` and the `dist` target; `make clean` removes `dist/` too. Keep `dist/` in `.gitignore` (ep01): the zip goes on a GitHub release, not in the repo.
2. `[TERM]` `make dist`, `unzip -l dist/topshooter-*.zip`.
3. `[TERM]` `otool -L build/topshooter` / `ldd build/topshooter`.
4. Test on another machine or user account.
5. `[CODE README.md]` Final pass: check the zombie and gun tables against `config.h` and `weapon.c`.
6. `[TERM]` `make clean && make test && make dist`.
7. Optional: create a GitHub release and attach the zip.

## Bug moment
`[BUG]` Temporarily link with `-lraylib` (shared) instead of `libraylib.a`, `make dist`, and run it on a machine without raylib: "Library not loaded: libraylib…". Switch back.

## Checkpoint
`[CHECKPOINT]` `git tag ep13` (and `v1.0`)
