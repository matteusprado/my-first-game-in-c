# Episode 02: Architecture before features

**Goal:** the skeleton every later episode plugs into: `Game`, `GameInput`, `InitGame` / `UpdateGame` / `DrawGame`, and a test program that passes. 15–20 min.

## Cold open (30 s)
`[TERM]` On `main`: `make test` scrolls "checking assets/maps/level1.txt…" and ends with "All tests passed". "That's 39 tests that play the game (walking, shooting, dying, buying guns) and not one of them opens a window. Today we set that up."

## Talking points

**The module pattern**
- `[DRAW]` One box per module: `player`, `map`, `enemy`, `shoot`, `hud`… Each is a struct plus `Init…`, `Update…`, `Draw…`.
- Why: when something breaks, you know which file to open. Easy to say in a video: "this episode adds one module."
- Show the final `src/` listing from `main` as the destination.

**All state in one struct: `Game`**
- What: one `Game` struct owns the map, the player, the shots, the enemies, the level, the score, and flags like `paused` and `gameOver`.
- Why: no globals scattered across files. Restarting is `*game = (Game){0}`. A test can create a `Game`, poke at it, and check it.
- `static Game game;` in `main`: the map array will be 64×64 tiles ×2, too big to comfortably put on the stack. Explain stack vs static storage in one sentence.

**Decision: `UpdateGame` never reads the keyboard**
- What: `main.c` is the only file that calls `IsKeyDown` or the mouse functions. It fills a `GameInput` struct and passes it in: `UpdateGame(&game, ReadInput(...))`.
- Why: a test can build the input by hand, `(GameInput){.move = {1, 0}, .fire = true}`, and run a frame. No window, no fake keyboard.
- What we didn't do: call `IsKeyDown` inside `UpdatePlayer`. Easier at first, impossible to test later.
- `[DRAW]` `main.c` (input, sound, files) → `GameInput` → `UpdateGame` (pure logic) → `Game` → `DrawGame`.

**Decision: textures live outside `Game`**
- `Assets` holds the textures and sounds, and `main.c` loads them. `DrawGame(&game, assets, …)` takes them as a parameter.
- Why: `LoadTexture` needs a window. Keeping textures out of `Game` means tests never need one.

**`config.h` holds every tuning number**
- Speeds, sizes, health, damage. Balancing the game later means editing one file.

**Our own tiny test framework**
- A `CHECK(cond)` macro that prints file, line and the failed expression, and counts failures. No library to install.
- `main()` runs each test function and returns 1 if any check failed, so `make test` fails too.

## Build steps

1. `[CODE src/game.h]` A first `GameInput` with only `move` and `pause`, and a first `Game` with `framesCounter` and `paused`. Say: "These structs will grow every episode."
2. `[CODE src/game.c]` `InitGame` (zero everything), `UpdateGame` (toggle pause, count frames), `DrawGame` (`ClearBackground(BLACK)`).
3. `[CODE src/main.c]` Add `static GameInput ReadInput(void)` that reads WASD and P. Comment at the top: "The only place that reads the keyboard and mouse."
4. Main loop becomes:
   ```c
   UpdateGame(&game, ReadInput());
   BeginDrawing();
   DrawGame(&game);
   EndDrawing();
   ```
5. `[CODE tests/test_game.c]` The `CHECK` macro (show the `do { } while (0)` trick and why it's needed after an `if`).
6. `[TEST]` `TestPause`: one frame with `.pause = true`, check `game.paused`, check `framesCounter` doesn't advance while paused.
7. `[CODE Makefile]` Add the `test` target: link every object except `main.o` (`GAME_OBJ := $(filter-out build/obj/main.o,$(OBJ))`) with `tests/test_game.c`.
8. `[TERM]` `make test` → "All tests passed".

## Bug moment
`[BUG]` Write `CHECK` without `do { … } while (0)`, then use it as `if (x) CHECK(a); else CHECK(b);`. The compiler error shows why the wrapper exists.

## Recap, teaser, challenge
- One struct holds the whole game; one function updates it from an input struct.
- Only `main.c` touches the keyboard, files and sound, so the logic is testable.
- Tests are a plain C program with one macro.
- **Next:** a soldier on screen who walks with WASD and aims at the mouse.
- **Challenge:** make a test fail on purpose and read the output.

## Checkpoint
`[CHECKPOINT]` `git tag ep02`
