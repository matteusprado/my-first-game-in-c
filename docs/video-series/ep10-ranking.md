# Episode 10: Ranking and name entry

**Goal:** after each exit you see a summary (time, kills, bonuses), type your name, and see that map's top 10 with your run highlighted. Rankings are saved to disk. 15–20 min.

## Cold open (30 s)
`[GAME]` Reach the exit, "LEVEL 2 ESCAPED", type "MATT", Enter, and your line lights up yellow at #3. "Five text files, a sorted insert, and people will replay your game for hours."

## Talking points

**What gets ranked**
- Per map, not per game: each level has its own `ranking1.txt` … `ranking5.txt`. Short runs are fun to replay.
- The score is `levelPoints` (kills + bonuses on that map). Ties go to the faster time (`levelFrames`).
- `RankingEntry`: `name` (up to 12 characters), `points`, `frames`.

**Decision: keep the list sorted, insert in place**
- `AddRankingEntry`: walk down until the new entry is better (`IsBetter`), shift the worse ones down one slot, write it in. The 11th falls off.
- Returns the place (0-based), or -1 if it didn't make the top 10. The HUD uses that to highlight the row in yellow.
- Why not sort after each insert? We could, but inserting into a sorted list is simpler and can't get the order wrong.
- `[DRAW]` inserting 250 points into [400, 300, 200, 100].

**Decision: a plain text file**
- One line per run: `points frames name`. `SaveRanking` with `snprintf`, `LoadRanking` with `sscanf("%d %d %12[^\r\n]")`.
- Explain `%12[^\r\n]`: up to 12 characters, anything except end of line. Names can contain spaces, and it can't overflow the buffer.
- Loading goes through `AddRankingEntry` again, so a hand-edited, unsorted file still comes out sorted.
- Missing file = empty ranking. Not an error.
- Files live next to the executable (we `ChangeDirectory` there in ep01).

**Who writes the file?**
- Same rule as sound: `UpdateGame` doesn't touch files at runtime. `SubmitName` sets `game->rankingChanged`, and `main.c` calls `SaveRanking(&game.ranking, RankingPath(game.level))`.
- (`StartLevel` does read the ranking with `LoadRanking`. Point out that this is the one exception, and that tests are fine with it because a missing file is an empty ranking.)

**Typing a name**
- `GetCharPressed()` in `main.c` → `GameInput.typed`, Backspace → `erase`. One character per frame.
- `TypeName` keeps only letters, digits and spaces, converts to upper case (the default raylib font looks better that way), and stops at 12.
- An empty or all-spaces name becomes "PLAYER".
- The name stays in `game->playerName` between levels, and even across restarts (`InitGame` saves and restores it), so you type it once.

**The flow after the exit**
- `[DRAW]` reach exit → `levelComplete` (summary + name entry) → Enter → `nameSubmitted` (ranking table) → Enter → next level (or victory after level 5).
- `UpdateLevelComplete` handles it; the game world is frozen behind a dark overlay meanwhile.
- The level timer stops when you reach the exit, so the time on the ranking is exact.

## Build steps

1. `[CODE src/ranking.h/.c]` `RankingEntry`, `Ranking`, `IsBetter`, `AddRankingEntry`, `SaveRanking`, `LoadRanking`, `RankingPath` (with raylib's `TextFormat`).
2. `[CODE src/game.h]` `playerName`, `ranking`, `rankingPlace`, `nameSubmitted`, `rankingChanged`; `typed` and `erase` in `GameInput`.
3. `[CODE src/game.c]` `TypeName`, `SubmitName`, `UpdateLevelComplete`. `CheckLevelEnd` now sets `levelComplete` instead of jumping to the next level.
4. `[CODE src/hud.c]` `DrawLevelCompleteScreen`, `DrawLevelSummary` (kills = level points minus bonuses), `DrawNameEntry` with a blinking cursor (`GetTime() * 2`), `DrawRankingTable`.
5. `[CODE src/main.c]` `input.typed = GetCharPressed()`, `input.erase`, save on `rankingChanged`.
6. `[GAME]` Play level 1 three times with different names. Open `build/ranking1.txt` in the editor.

## Bug moment
`[BUG]` Load with `"%d %d %s"`. Save a name with a space, "BIG MATT", restart: the ranking shows "BIG". Switch to `%12[^\r\n]`.

## Tests
- `[TEST]` `TestRankingOrder`: more points first; same points, faster first; the 11th entry returns -1.
- `[TEST]` `TestRankingSaveLoad`: save to a temp file, load it back, compare.
- `[TEST]` `TestNameEntry`: typing, Backspace, the character filter, the 12-character limit, the blank name.

## Recap, teaser, challenge
- A sorted insert is all a leaderboard needs.
- Text files with `snprintf` / `sscanf`, with a width limit.
- The logic reports, `main.c` saves.
- **Next:** something to spend those points on. Shotgun, rifle and a shop.
- **Challenge:** show your best previous time on the HUD while you play the level.

## Checkpoint
`[CHECKPOINT]` `git tag ep10`
