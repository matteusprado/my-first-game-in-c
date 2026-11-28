# Episode 00: What we're building (trailer)

**Goal:** make people want to watch episode 1. ~2 minutes. No code walkthrough, only glimpses.

## Shot list and talking points

**0:00–0:15 — Hook** `[GAME]`
- Open on gameplay: sneaking past a zombie whose yellow cone sweeps left and right, then it turns red and starts shooting.
- `[CAM]` "Everything you just saw is about 2,400 lines of plain C. No engine. Let's build it from an empty folder."

**0:15–0:50 — The game** `[GAME]` montage, voice over:
- Five maps of buildings, rooms and doors. Find the exit, which is always guarded.
- Zombies stand still and look around. **Yellow** cone: hasn't seen you. **Red**: chasing and shooting. **Orange**: lost you, walking to where you were.
- Walls and closed doors block their sight. Gunshots are loud: they hear you through walls.
- Kill zombies for points, buy a shotgun or a rifle between levels.
- Top 10 per map, with your name and time.

**0:50–1:20 — What you'll learn** `[CAM]` with quick cuts to code:
- A game loop, and why we count frames instead of seconds. `[CODE main.c:main]`
- Maps written as text files you can edit in any editor. `[CODE assets/maps/level1.txt]`
- Collision that slides along walls. `[GAME]` slow-motion wall slide.
- Vision cones with ray casting. `[DRAW]` fan of rays stopping at a wall.
- A small AI state machine.
- Unit tests that play the game without opening a window. `[TERM] make test` → "All tests passed".
- Making it run on any screen, and shipping a zip.

**1:20–1:45 — Tools** `[CAM]`
- C99, [raylib](https://www.raylib.com), `make`. Works on macOS and Linux.
- Why C + raylib: nothing is hidden. Every pixel and every frame is code you wrote, and raylib's API is small enough to learn in an afternoon.
- Sprites from Kenney's *Topdown Shooter* pack (CC0, free). We focus on code, not art.
- Fun fact: the project started from raylib's *asteroids survival* example game, and grew from there.

**1:45–2:00 — Call to action** `[CAM]`
- "You should know some C: loops, structs, pointers. If you've never made a game, perfect."
- "Code for every episode is tagged on GitHub, link below. Episode 1: an empty window, and the loop that runs the whole game."

## Footage to capture from `main`

- Level 1 opening: grass, first building, `LEVEL 1 — FIND THE EXIT` banner.
- A zombie switching yellow → red → orange (break line of sight behind a wall).
- Shotgun spread hitting a big red zombie.
- The shop screen and the ranking table with your name highlighted in yellow.
- Options menu changing resolution.
- `make test` output.
