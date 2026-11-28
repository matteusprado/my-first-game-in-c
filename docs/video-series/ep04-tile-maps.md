# Episode 04: Tile maps from text files

**Goal:** level 1 drawn on screen from `assets/maps/level1.txt`: grass, wood and concrete floors, walls with orange edges, doors, crates. 20–25 min.

## Cold open (30 s)
`[CODE assets/maps/level1.txt]` side by side with `[GAME]` level 1. Change one `.` to `C` in the text file, rerun, and a crate appears. "Our level editor is a text editor."

## Talking points

**What a tile map is**
- `[DRAW]` A grid of 64×64 squares (`TILE_SIZE 64`). Each square stores a number from an enum: `TILE_WOOD`, `TILE_WALL`, `TILE_DOOR`…
- World position → tile: `floor(x / TILE_SIZE)`. Tile → world center: `(x + 0.5) * TILE_SIZE`. These two conversions are used everywhere (`GetTileAt`, `TileCenter`).
- Storage: a fixed `Tile tiles[MAP_MAX_HEIGHT][MAP_MAX_WIDTH]` (64×64). No malloc: maps have a size limit, and that's fine.

**Decision: levels are plain text, one character per tile**
- Legend: `#` wall, `.` wood, `:` concrete, `,` grass, `D` door, `C` crate, `P` player start, `E` exit, `s` / `b` small / big zombie.
- Why: any editor works, `git diff` shows level changes, and you can see the level's shape at a glance.
- What we didn't do: a binary format or the Tiled editor. Great tools, but more code than this game needs.

**Decision: parse from a string, separately from loading the file**
- `LoadMapFromText(map, text)` does the work. `LoadMap(map, path)` only reads the file and calls it.
- Why: tests can describe a tiny map in a C string. No files needed.

**Be forgiving with bad input**
- Short lines get padded with wall. An unknown character becomes wall and logs a warning. `\r` (Windows line endings) is skipped.
- A missing file gives an empty walled room with an exit, so the game still runs, and logs an error.
- Why: a typo in a map shouldn't crash the game.

**The floor under things**
- A crate, door, the player start or a zombie stands on *something*. Which floor do we draw under it?
- `FillFloorsUnderObjects` borrows the floor from a neighbouring tile, so a crate outside sits on grass and one inside sits on wood.
- `markers` remembers which cells held `P`, `s`, `b` during parsing; afterwards they become plain floor.

**Walls without a texture**
- `DrawWall`: a dark gray square, plus an orange strip on each side that faces a non-wall tile. Looks like Kenney's building style with no wall sprite at all.

**Doors face the right way**
- The door sprite is horizontal. `DrawDoor` rotates it 90° when there's a wall above or below it.

**Only draw what the camera sees**
- `DrawMap` takes a `view` rectangle and loops only over the tiles inside it. Today the view is the window; in ep05 it follows the camera.

## Build steps

1. Copy the level files into `assets/maps/`. Show `level1.txt`.
2. `[CODE src/map.h]` The `Tile` enum, the `Map` struct (`width`, `height`, `tiles`, `floors`, `playerStart`), `MapTextures`.
3. `[CODE src/map.c:LoadMapFromText]` Loop over characters: `\n` moves to the next row, the `switch` maps each character to a tile. Track the widest row.
4. Pad short rows with wall.
5. `[CODE src/map.c:LoadMap]` `LoadFileText` / `UnloadFileText`, then the fallback room.
6. `[CODE src/map.c:FillFloorsUnderObjects]` with the `dx`/`dy` neighbour arrays. Explain the four-neighbours pattern; it comes back in the level test in ep09.
7. `[CODE src/map.c:DrawMap]`, `DrawWall`, `DrawDoor`, `FloorTexture`.
8. `[CODE src/game.c]` `Map map` in `Game`; `InitGame` calls `LoadMap(&game->map, "assets/maps/level1.txt")` and puts the player at `map.playerStart`.
9. `[CODE src/main.c]` Load the five tile textures into `assets.tiles`.
10. `[GAME]` The level appears. It's bigger than the screen, so we only see the top-left. "Next episode: the camera."

Leave enemy spawns (`s`, `b`) as plain floor for now, and say so. They come back in ep07. The `E` exit tile is drawn by `DrawExit` (a green square that says EXIT) but does nothing until ep09.

## Bug moment
`[BUG]` Index the array as `tiles[x][y]` instead of `tiles[y][x]`. The level comes out mirrored diagonally. "Rows first: y, then x. That's why there's a `// [y][x]` comment in the header."

## Tests
- `[TEST]` `TestMapParsing`: a 10×9 test map in a string, then a weird one (`"####\n#Psb\n#:,C#\n#x\n"`) that checks padding, unknown characters, the crate sitting on grass, and a map with no `P` returning false.

## Recap, teaser, challenge
- A tile map is a 2D array plus two conversion functions.
- Text maps are easy to make, read and diff.
- Parse from strings so tests don't need files.
- **Next:** stop walking through walls, and make the camera follow the player.
- **Challenge:** add a new floor tile character (e.g. `~` for water) with its own color.

## Checkpoint
`[CHECKPOINT]` `git tag ep04`
