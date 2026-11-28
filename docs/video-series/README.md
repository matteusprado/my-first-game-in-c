# Video series: Build a top-down zombie shooter in C

Scripts and recording notes for a YouTube series that rebuilds this game from an empty folder, one feature per episode, and explains each design decision along the way.

## Who it's for

Viewers who know some C (loops, functions, structs, pointers, header files) but have never made a game or used raylib. We don't teach C syntax on camera. We explain the game ideas, and why the code is written the way it is.

## What they'll have at the end

A finished game: five maps, zombies that see, hear, chase and search, three guns, a shop, a top-10 ranking per map, an options menu with resolution, fullscreen and sensitivity, unit tests, and a zip anyone can download and play.

## Episodes

| # | File | Title | Length | Ends with |
|---|---|---|---|---|
| 00 | [ep00-trailer.md](ep00-trailer.md) | What we're building | ~2 min | (trailer) |
| 01 | [ep01-setup-and-game-loop.md](ep01-setup-and-game-loop.md) | Setup, Makefile and the game loop | 15–20 min | An empty window at 60 FPS |
| 02 | [ep02-architecture.md](ep02-architecture.md) | Architecture before features | 15–20 min | `Game`, `GameInput`, a passing test |
| 03 | [ep03-player.md](ep03-player.md) | The player | 15–20 min | A soldier who walks and aims |
| 04 | [ep04-tile-maps.md](ep04-tile-maps.md) | Tile maps from text files | 20–25 min | Level 1 drawn from a `.txt` file |
| 05 | [ep05-collisions-camera-doors.md](ep05-collisions-camera-doors.md) | Collisions, camera and doors | 20–25 min | Walk the whole map, open doors |
| 06 | [ep06-shooting-and-sound.md](ep06-shooting-and-sound.md) | Shooting and sound | 15–20 min | Bullets that stop at walls, with sound |
| 07 | [ep07-zombies-vision.md](ep07-zombies-vision.md) | Zombies I: stats and vision | 20–25 min | Zombies with vision cones |
| 08 | [ep08-zombies-ai.md](ep08-zombies-ai.md) | Zombies II: the AI state machine | 25 min | Zombies that chase, shoot, search and hear |
| 09 | [ep09-levels-win-hud.md](ep09-levels-win-hud.md) | Levels, win condition and HUD | 20–25 min | Five levels, points and bonuses |
| 10 | [ep10-ranking.md](ep10-ranking.md) | Ranking and name entry | 15–20 min | A saved top 10 per map |
| 11 | [ep11-weapons-and-shop.md](ep11-weapons-and-shop.md) | Weapons and the shop | 20–25 min | Shotgun, rifle and a shop |
| 12 | [ep12-resolution-and-options.md](ep12-resolution-and-options.md) | Resolution, fullscreen and options | 25 min | Any screen, an options menu |
| 13 | [ep13-shipping-and-wrap-up.md](ep13-shipping-and-wrap-up.md) | Shipping and wrap-up | 15 min | A zip you can send to a friend |

The order isn't the order the code was first written in. It's chosen so the game **compiles and runs at the end of every episode**, and so each episode adds one thing you can see.

## Cue legend

The scripts use these cues to mark what's on screen:

| Cue | Meaning |
|---|---|
| `[CAM]` | You, talking to the camera (or voice over a still) |
| `[GAME]` | Gameplay footage |
| `[CODE file:Function]` | Editor open on that function |
| `[TERM]` | Terminal, with the command shown |
| `[DRAW]` | Whiteboard or diagram (Excalidraw, tldraw, paper) |
| `[BUG]` | Deliberately type the wrong version first, run it, then fix it |
| `[TEST]` | Write or run a unit test |
| `[CHECKPOINT]` | Commit and tag the end of the episode |

Talking points are bullets, not a word-for-word script. Say them your way.

## Every episode has the same shape

1. **Goal**: what works at the end.
2. **Cold open (~30 s)**: show the finished feature in the real game first, so viewers know where we're going.
3. **Talking points**: each decision as *what we do → why → what we didn't do*.
4. **Build steps**: in order, with cues.
5. **Bug moment**: a real mistake shown and fixed on camera. Viewers learn more from these than from perfect code.
6. **Tests**: which tests from `tests/test_game.c` get written in this episode.
7. **Recap, teaser, challenge**: 3 bullets of recap, a teaser for the next episode, and a small challenge to try at home.
8. **Checkpoint**: commit and tag.

## Recording workflow

**Keep `main` as the finished game.** Use it for the trailer, the cold opens and B-roll.

**Rebuild on a separate branch**, so viewers can download the code as it was at the end of each episode:

```sh
git switch --orphan series   # empty branch: no history, tracked files removed
# ...record episode 1, writing the code...
git add -A && git commit -m "Episode 1: setup and game loop"
git tag ep01
git push origin series --tags
```

Put the tag link in each video's description: `https://github.com/<you>/<repo>/tree/ep01`.

Tips:
- Copy assets (`assets/`) in once, in episode 1. Drawing sprites isn't what this series teaches.
- Have `main` open in a second editor window. Rewrite each function while looking at the finished one, but **type it on camera**. Pasting whole files loses viewers.
- Bump the editor font to 18–20 pt and hide the sidebar.
- Record `make run` in a window, not fullscreen, until episode 12.
- Run `make test` at the end of every episode from episode 2 on, on camera. A green "All tests passed" is a good last shot.
