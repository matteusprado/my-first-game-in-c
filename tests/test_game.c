// Unit tests for the game logic. No window is opened: only Init/Update
// functions run, with input built by hand. Run with `make test` (from the
// project folder, so the level files in assets/maps/ are found).
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "game.h"
#include "level.h"
#include "menu.h"
#include "settings.h"
#include "raymath.h"

static int failures = 0;

static const Weapon *PISTOL = &WEAPONS[WEAPON_PISTOL];

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                   \
      failures++;                                                              \
    }                                                                          \
  } while (0)

// A small map for tests:
//   a wall pillar at (5,3)-(5,4), a door at (4,6) between two rooms.
static const char *TEST_MAP = "##########\n"
                              "#P.......#\n"
                              "#........#\n"
                              "#....#...#\n"
                              "#....#...#\n"
                              "#........#\n"
                              "####D#####\n"
                              "#........#\n"
                              "##########\n";

static Map testMap; // static: maps are too big to copy around on the stack

static void LoadTestMap(void) { CHECK(LoadMapFromText(&testMap, TEST_MAP)); }

// An enemy at tile (x, y) facing 'rotation' degrees (0 = right, 90 = down)
static Enemy EnemyAt(int x, int y, float rotation) {
  Enemy enemy;
  InitEnemy(&enemy, ENEMY_SMALL, TileCenter(x, y), 1.0f);
  enemy.rotation = rotation;
  enemy.baseRotation = rotation;
  return enemy;
}

static void KillAllEnemies(Game *game) {
  for (int e = 0; e < game->enemyCount; e++)
    game->enemies[e].active = false;
}

// Put the player on the exit and play one frame.
static void ReachExit(Game *game) {
  game->player.position = game->map.exit;
  UpdateGame(game, (GameInput){0});
}

// Type 'name' one character per frame, like the keyboard does.
static void TypeName(Game *game, const char *name) {
  for (const char *c = name; *c; c++)
    UpdateGame(game, (GameInput){.typed = *c});
}

// Leave only enemies[index] alive, standing on top of the player.
static void KeepOnlyEnemyOnPlayer(Game *game, int index) {
  KillAllEnemies(game);
  game->enemies[index].active = true;
  game->enemies[index].position = game->player.position;
}

static int FindEnemyOfType(const Game *game, EnemyType type) {
  for (int e = 0; e < game->enemyCount; e++) {
    if (game->enemies[e].type == type)
      return e;
  }
  return -1;
}

//------------------------------------------------------------------------------
// Map
//------------------------------------------------------------------------------

static void TestMapParsing(void) {
  LoadTestMap();
  CHECK(testMap.width == 10);
  CHECK(testMap.height == 9);
  CHECK(testMap.tiles[0][0] == TILE_WALL);
  CHECK(testMap.tiles[2][2] == TILE_WOOD);
  CHECK(testMap.tiles[6][4] == TILE_DOOR);
  CHECK(Vector2Equals(testMap.playerStart, TileCenter(1, 1)));

  static Map map;
  CHECK(LoadMapFromText(&map, "####\n#Psb\n#:,C#\n#x\n"));
  CHECK(map.width == 5);                    // widest line
  CHECK(map.tiles[1][4] == TILE_WALL);      // short line padded with wall
  CHECK(map.tiles[3][1] == TILE_WALL);      // unknown character
  CHECK(map.tiles[2][1] == TILE_CONCRETE);
  CHECK(map.tiles[2][2] == TILE_GRASS);
  CHECK(map.tiles[2][3] == TILE_CRATE);
  CHECK(map.floors[2][3] == TILE_GRASS);    // crate drawn on grass
  CHECK(map.tiles[1][1] == TILE_CONCRETE);  // P takes the floor below it
  CHECK(map.spawnCount == 2);
  CHECK(map.spawns[0].type == ENEMY_SMALL);
  CHECK(map.spawns[1].type == ENEMY_BIG);

  CHECK(!LoadMapFromText(&map, "####\n#..#\n####\n")); // no player start

  CHECK(LoadMapFromText(&map, "#####\n#P,E#\n#####\n"));
  CHECK(map.hasExit);
  CHECK(map.tiles[1][3] == TILE_EXIT);
  CHECK(map.floors[1][3] == TILE_GRASS); // drawn on the floor next to it
  CHECK(!IsSolid(TILE_EXIT));
  CHECK(Vector2Equals(map.exit, TileCenter(3, 1)));
}

// Flood fill from the player start. Doors count as open, walls/crates don't.
static bool AllFloorReachable(const Map *map) {
  static bool seen[MAP_MAX_HEIGHT][MAP_MAX_WIDTH];
  static int stackX[MAP_MAX_WIDTH * MAP_MAX_HEIGHT];
  static int stackY[MAP_MAX_WIDTH * MAP_MAX_HEIGHT];
  int top = 0;

  for (int y = 0; y < map->height; y++)
    for (int x = 0; x < map->width; x++)
      seen[y][x] = false;

  int sx = (int)(map->playerStart.x / TILE_SIZE);
  int sy = (int)(map->playerStart.y / TILE_SIZE);
  seen[sy][sx] = true;
  stackX[top] = sx;
  stackY[top++] = sy;

  const int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
  while (top > 0) {
    top--;
    int x = stackX[top], y = stackY[top];
    for (int i = 0; i < 4; i++) {
      int nx = x + dx[i], ny = y + dy[i];
      if (nx < 0 || ny < 0 || nx >= map->width || ny >= map->height)
        continue;
      Tile t = map->tiles[ny][nx];
      if (seen[ny][nx] || t == TILE_WALL || t == TILE_CRATE)
        continue;
      seen[ny][nx] = true;
      stackX[top] = nx;
      stackY[top++] = ny;
    }
  }

  for (int y = 0; y < map->height; y++) {
    for (int x = 0; x < map->width; x++) {
      Tile t = map->tiles[y][x];
      if (t != TILE_WALL && t != TILE_CRATE && !seen[y][x]) {
        printf("  unreachable tile (%d, %d)\n", x, y);
        return false;
      }
    }
  }
  return true;
}

static void TestLevelFiles(void) {
  static Game game;

  for (int level = 0; level < MAX_LEVELS; level++) {
    const char *path = LEVELS[level].mapFile;
    printf("  checking %s\n", path);

    // Exactly one player start
    char *text = LoadFileText(path);
    CHECK(text != NULL);
    if (text == NULL)
      continue;
    int starts = 0, exits = 0;
    for (const char *c = text; *c; c++) {
      starts += (*c == 'P');
      exits += (*c == 'E');
    }
    UnloadFileText(text);
    CHECK(starts == 1);
    CHECK(exits == 1);

    game = (Game){.level = level};
    StartLevel(&game);
    const Map *map = &game.map;

    // At least 5 times the window area
    CHECK(map->width * map->height * TILE_SIZE * TILE_SIZE >=
          5 * SCREEN_WIDTH * SCREEN_HEIGHT);
    CHECK(game.enemyCount >= 1 && game.enemyCount <= MAX_ENEMIES);

    // Closed border, so nobody can leave the map
    for (int x = 0; x < map->width; x++) {
      CHECK(IsSolid(map->tiles[0][x]));
      CHECK(IsSolid(map->tiles[map->height - 1][x]));
    }
    for (int y = 0; y < map->height; y++) {
      CHECK(IsSolid(map->tiles[y][0]));
      CHECK(IsSolid(map->tiles[y][map->width - 1]));
    }

    // Every zombie starts outside the first screen the player sees
    Camera2D camera =
        GameCamera(&game, (Vector2){SCREEN_WIDTH, SCREEN_HEIGHT});
    Rectangle view = {camera.target.x - camera.offset.x,
                      camera.target.y - camera.offset.y, SCREEN_WIDTH,
                      SCREEN_HEIGHT};
    for (int e = 0; e < game.enemyCount; e++) {
      const Enemy *enemy = &game.enemies[e];
      CHECK(!CheckCollisionCircleRec(enemy->position, enemy->radius, view));
    }
    CHECK(game.map.hasExit);
    CHECK(!CheckCollisionPointRec(game.map.exit, view)); // has to be found

    CHECK(AllFloorReachable(map));
  }
}

//------------------------------------------------------------------------------
// Player
//------------------------------------------------------------------------------

static void TestDiagonalMoveIsNotFaster(void) {
  LoadTestMap();
  Player player;
  InitPlayer(&player, TileCenter(3, 2));
  Vector2 start = player.position;

  UpdatePlayer(&player, (Vector2){1, -1}, (Vector2){0, 0}, &testMap);

  // Small tolerance: floats lose some precision
  float distance = Vector2Distance(start, player.position);
  CHECK(fabsf(distance - PLAYER_SPEED) < 0.001f);
}

static void TestPlayerBlockedByWalls(void) {
  LoadTestMap();
  Player player;
  InitPlayer(&player, TileCenter(1, 1));

  for (int i = 0; i < 50; i++)
    UpdatePlayer(&player, (Vector2){-1, 0}, (Vector2){0, 0}, &testMap);
  CHECK(player.position.x >= TILE_SIZE + PLAYER_RADIUS); // stopped at wall

  // Pushing diagonally into the top wall still slides to the right
  float startX = player.position.x;
  for (int i = 0; i < 10; i++)
    UpdatePlayer(&player, (Vector2){1, -1}, (Vector2){0, 0}, &testMap);
  CHECK(player.position.x > startX);
  CHECK(player.position.y >= TILE_SIZE + PLAYER_RADIUS);
}

//------------------------------------------------------------------------------
// Shots
//------------------------------------------------------------------------------

// Fire a player shot from 'from' to the right
static bool FireRight(Shoot shoots[MAX_SHOOTS], Vector2 from) {
  return FireShoot(shoots, MAX_SHOOTS, from, (Vector2){1, 0},
                   PISTOL->shotSpeed, PISTOL->damage);
}

static void TestShootPool(void) {
  LoadTestMap();
  Shoot shoots[MAX_SHOOTS];
  ClearShoots(shoots, MAX_SHOOTS);
  Vector2 from = TileCenter(2, 2);

  for (int i = 0; i < MAX_SHOOTS; i++)
    CHECK(FireRight(shoots, from));
  CHECK(!FireRight(shoots, from)); // pool is full
  CHECK(FloatEquals(shoots[0].damage, PISTOL->damage));

  for (int i = 0; i < 100; i++) // long enough to hit the right wall
    UpdateShoots(shoots, MAX_SHOOTS, &testMap);

  for (int i = 0; i < MAX_SHOOTS; i++)
    CHECK(!shoots[i].active);
  CHECK(FireRight(shoots, from)); // slots are reusable
}

static void TestShotStopsAtWall(void) {
  LoadTestMap();
  Shoot shoots[MAX_SHOOTS];
  ClearShoots(shoots, MAX_SHOOTS);

  // Fire right at the pillar at (5,3); it must stop before passing it
  FireRight(shoots, TileCenter(3, 3));
  for (int i = 0; i < 20 && shoots[0].active; i++)
    UpdateShoots(shoots, MAX_SHOOTS, &testMap);

  CHECK(!shoots[0].active);
  CHECK(shoots[0].position.x < 6 * TILE_SIZE);
}

//------------------------------------------------------------------------------
// Enemies
//------------------------------------------------------------------------------

static int HitsToKill(EnemyType type) {
  Enemy enemy;
  InitEnemy(&enemy, type, (Vector2){0, 0}, 1.0f);
  int hits = 0;
  while (enemy.active && hits < 100) {
    DamageEnemy(&enemy, PISTOL->damage);
    hits++;
  }
  return hits;
}

static void TestHitsToKill(void) {
  CHECK(HitsToKill(ENEMY_SMALL) == 6);
  CHECK(HitsToKill(ENEMY_BIG) == 14);
}

static void TestEnemiesSameSize(void) {
  Enemy small, big;
  InitEnemy(&small, ENEMY_SMALL, (Vector2){0, 0}, 1.0f);
  InitEnemy(&big, ENEMY_BIG, (Vector2){0, 0}, 1.0f);
  CHECK(FloatEquals(small.radius, big.radius));
  CHECK(big.maxHealth > small.maxHealth); // big ones are just tougher
  CHECK(big.shotDamage > small.shotDamage);
  CHECK(big.contactDamage > small.contactDamage);
}

static void TestVision(void) {
  LoadTestMap();

  Enemy right = EnemyAt(1, 2, 0); // looking right along row 2
  CHECK(EnemyCanSee(&right, TileCenter(4, 2), &testMap));  // in front
  CHECK(!EnemyCanSee(&right, TileCenter(8, 2), &testMap)); // too far (448px)
  CHECK(!EnemyCanSee(&right, TileCenter(2, 5), &testMap)); // outside the cone

  Enemy left = EnemyAt(3, 2, 180); // looking left
  CHECK(!EnemyCanSee(&left, TileCenter(4, 2), &testMap)); // behind it

  Enemy pillar = EnemyAt(3, 3, 0); // the pillar at (5,3) is in the way
  CHECK(!EnemyCanSee(&pillar, TileCenter(7, 3), &testMap));

  // The door at (4,6) blocks sight until the player opens it
  Enemy down = EnemyAt(4, 5, 90);
  CHECK(!EnemyCanSee(&down, TileCenter(4, 7), &testMap));
  OpenDoorsTouching(&testMap, TileCenter(4, 5), 40);
  CHECK(testMap.tiles[6][4] == TILE_DOOR_OPEN);
  CHECK(EnemyCanSee(&down, TileCenter(4, 7), &testMap));
}

static void TestIdleEnemyStandsStill(void) {
  LoadTestMap();
  Enemy enemy = EnemyAt(3, 2, 180);   // looking away from the player
  Vector2 player = TileCenter(6, 2);  // behind it, close

  for (int i = 0; i < 60; i++)
    UpdateEnemy(&enemy, player, &testMap);

  CHECK(enemy.state == ENEMY_IDLE);
  CHECK(Vector2Equals(enemy.position, TileCenter(3, 2)));
}

static void TestEnemyChasesThenSearches(void) {
  LoadTestMap();
  Enemy enemy = EnemyAt(1, 3, 0);
  Vector2 player = TileCenter(4, 3);

  UpdateEnemy(&enemy, player, &testMap);
  CHECK(enemy.state == ENEMY_CHASE);
  CHECK(enemy.position.x > TileCenter(1, 3).x); // moved towards the player

  // The player runs behind the pillar, out of sight
  Vector2 seenAt = player;
  player = TileCenter(7, 4);
  UpdateEnemy(&enemy, player, &testMap);
  CHECK(enemy.state == ENEMY_SEARCH);
  CHECK(Vector2Equals(enemy.lastSeen, seenAt));

  // It walks to where it last saw the player, then looks around
  for (int i = 0; i < 300 && enemy.state == ENEMY_SEARCH; i++)
    UpdateEnemy(&enemy, player, &testMap);
  CHECK(enemy.state == ENEMY_IDLE);
  CHECK(Vector2Distance(enemy.position, seenAt) < 5);
}

static void TestEnemyShootsWhenChasing(void) {
  LoadTestMap();
  Vector2 player = TileCenter(4, 3);

  // Looking away: never fires
  Enemy idle = EnemyAt(1, 3, 180);
  for (int i = 0; i < 200; i++)
    CHECK(!UpdateEnemy(&idle, player, &testMap));

  // Sees the player: waits the reaction time, then fires every fireFrames
  Enemy enemy = EnemyAt(1, 3, 0);
  enemy.speed = 0; // stay put so it keeps seeing the player
  int firstShot = 0;
  for (int frame = 1; frame <= 200 && !firstShot; frame++)
    if (UpdateEnemy(&enemy, player, &testMap))
      firstShot = frame;
  CHECK(firstShot == ENEMY_REACTION_FRAMES);

  int secondShot = 0;
  for (int frame = 1; frame <= 200 && !secondShot; frame++)
    if (UpdateEnemy(&enemy, player, &testMap))
      secondShot = frame;
  CHECK(secondShot == SMALL_ENEMY_FIRE_FRAMES);
}

static void TestHearing(void) {
  LoadTestMap();
  // In the open, heard from across the room (448px)
  Enemy open = EnemyAt(1, 2, 180);
  CHECK(EnemyHearsShot(&open, TileCenter(8, 2), &testMap));

  // The pillar at (5,3) is in the way: the range is halved
  Enemy nearPillar = EnemyAt(4, 3, 180);
  CHECK(EnemyHearsShot(&nearPillar, TileCenter(6, 3), &testMap)); // 128px
  Enemy farPillar = EnemyAt(3, 3, 180);
  CHECK(!EnemyHearsShot(&farPillar, TileCenter(7, 3), &testMap)); // 256px

  // Dead enemies hear nothing
  open.active = false;
  CHECK(!EnemyHearsShot(&open, TileCenter(8, 2), &testMap));
}

static void TestShotAlertsEnemy(void) {
  LoadTestMap();
  Enemy enemy = EnemyAt(3, 2, 180);
  AlertEnemy(&enemy, TileCenter(6, 2));
  CHECK(enemy.state == ENEMY_SEARCH);
  CHECK(fabsf(enemy.rotation) < 1); // turned to face the shooter (right)
}

//------------------------------------------------------------------------------
// Whole game
//------------------------------------------------------------------------------

static Game game; // static: the map makes Game too big for the stack

static void TestShotHitsEnemy(void) {
  InitGame(&game);
  KillAllEnemies(&game);

  int index = FindEnemyOfType(&game, ENEMY_SMALL);
  CHECK(index >= 0);
  Enemy *enemy = &game.enemies[index];
  enemy->active = true;
  enemy->speed = 0;

  // Aim right and put the enemy where the next shot will be after one frame
  GameInput input = {.mouse = {game.player.position.x + 500,
                               game.player.position.y},
                     .fire = true};
  UpdatePlayer(&game.player, (Vector2){0, 0}, input.mouse, &game.map);
  enemy->position =
      Vector2Add(PlayerGunTip(&game.player), (Vector2){PISTOL->shotSpeed, 0});

  UpdateGame(&game, input);

  CHECK(FloatEquals(enemy->health, SMALL_ENEMY_HEALTH - PISTOL->damage));
  CHECK(!game.shoots[0].active); // the shot was used up
  CHECK(enemy->state != ENEMY_IDLE); // and the enemy noticed
}

static void TestKillGivesPoints(void) {
  InitGame(&game);
  KillAllEnemies(&game);

  int index = FindEnemyOfType(&game, ENEMY_SMALL);
  Enemy *enemy = &game.enemies[index];
  enemy->active = true;
  enemy->speed = 0;
  enemy->health = 1; // the next shot kills it

  GameInput input = {.mouse = {game.player.position.x + 500,
                               game.player.position.y},
                     .fire = true};
  UpdatePlayer(&game.player, (Vector2){0, 0}, input.mouse, &game.map);
  enemy->position =
      Vector2Add(PlayerGunTip(&game.player), (Vector2){PISTOL->shotSpeed, 0});

  UpdateGame(&game, input);

  CHECK(!enemy->active);
  CHECK(game.points == SMALL_ENEMY_POINTS);
}

static void TestContactDamage(void) {
  InitGame(&game);
  KeepOnlyEnemyOnPlayer(&game, FindEnemyOfType(&game, ENEMY_SMALL));
  UpdateGame(&game, (GameInput){0});
  CHECK(FloatEquals(game.player.health,
                    PLAYER_MAX_HEALTH - SMALL_ENEMY_CONTACT_DAMAGE));

  // Still touching on the next frame, but invincibility blocks the damage
  UpdateGame(&game, (GameInput){0});
  CHECK(FloatEquals(game.player.health,
                    PLAYER_MAX_HEALTH - SMALL_ENEMY_CONTACT_DAMAGE));

  InitGame(&game);
  KeepOnlyEnemyOnPlayer(&game, FindEnemyOfType(&game, ENEMY_BIG));
  UpdateGame(&game, (GameInput){0});
  CHECK(FloatEquals(game.player.health,
                    PLAYER_MAX_HEALTH - BIG_ENEMY_CONTACT_DAMAGE));
}

static void TestEnemyShotHurtsPlayer(void) {
  InitGame(&game);
  KillAllEnemies(&game);
  game.enemies[0].active = true; // keep one so the level doesn't end
  game.enemies[0].speed = 0;

  FireShoot(game.enemyShoots, MAX_ENEMY_SHOOTS, game.player.position,
            (Vector2){1, 0}, ENEMY_SHOOT_SPEED, BIG_ENEMY_SHOT_DAMAGE);
  UpdateGame(&game, (GameInput){0});

  CHECK(FloatEquals(game.player.health,
                    PLAYER_MAX_HEALTH - BIG_ENEMY_SHOT_DAMAGE));
  CHECK(!game.enemyShoots[0].active); // the shot was used up
}

static void TestGunshotAlertsEnemiesThatHear(void) {
  InitGame(&game);
  KillAllEnemies(&game);
  LoadMapFromText(&game.map, TEST_MAP);
  game.player.position = TileCenter(2, 2);

  Enemy *nearby = &game.enemies[0]; // same room, looking away
  *nearby = EnemyAt(7, 2, 0);
  Enemy *behindDoor = &game.enemies[1]; // other room, 5+ tiles away
  *behindDoor = EnemyAt(8, 7, 0);
  nearby->speed = behindDoor->speed = 0;

  UpdateGame(&game, (GameInput){.mouse = {0, game.player.position.y},
                                .fire = true}); // fire left, away from both

  CHECK(nearby->state != ENEMY_IDLE); // turned around (and may already see you)
  CHECK(behindDoor->state == ENEMY_IDLE);
}

static void TestPlayerOpensDoor(void) {
  InitGame(&game);
  KillAllEnemies(&game);
  game.enemies[0].active = true; // keep one so the level doesn't end
  game.enemies[0].position = TileCenter(8, 7);
  LoadMapFromText(&game.map, TEST_MAP);
  game.player.position = TileCenter(4, 5);

  for (int i = 0; i < 30; i++)
    UpdateGame(&game, (GameInput){.move = {0, 1}}); // walk down

  CHECK(game.map.tiles[6][4] == TILE_DOOR_OPEN);
  CHECK(game.player.position.y > 7 * TILE_SIZE); // through the door
}

static void TestLevelProgression(void) {
  InitGame(&game);
  CHECK(game.level == 0);
  CHECK(game.enemyCount == game.map.spawnCount);
  CHECK(EnemiesAlive(&game) == game.enemyCount);

  for (int level = 1; level < MAX_LEVELS; level++) {
    int previousCount = game.enemyCount;
    game.player.health = 1;
    KillAllEnemies(&game);
    UpdateGame(&game, (GameInput){0});
    CHECK(!game.levelComplete); // killing everything is not enough

    ReachExit(&game);
    CHECK(game.levelComplete); // name entry
    CHECK(game.level == level - 1);
    UpdateGame(&game, (GameInput){.next = true});
    CHECK(game.nameSubmitted); // ranking
    CHECK(!game.levelCleared);
    UpdateGame(&game, (GameInput){.next = true});
    CHECK(!game.levelComplete);
    CHECK(game.levelCleared); // waits in the shop

    UpdateGame(&game, (GameInput){.next = true});
    CHECK(!game.levelCleared);
    CHECK(game.level == level);
    CHECK(game.player.health == PLAYER_MAX_HEALTH); // refilled
    CHECK(Vector2Equals(game.player.position, game.map.playerStart));
    CHECK(EnemiesAlive(&game) == game.map.spawnCount);
    CHECK(game.enemyCount > previousCount); // more zombies every level
  }

  ReachExit(&game);
  UpdateGame(&game, (GameInput){.next = true});
  UpdateGame(&game, (GameInput){.next = true});
  CHECK(game.gameOver);
  CHECK(game.victory);
}

static void TestExitWithEnemiesAliveNoBonus(void) {
  InitGame(&game);
  CHECK(EnemiesAlive(&game) > 0);
  ReachExit(&game);
  CHECK(game.levelComplete);
  CHECK(!game.clearBonus);
  CHECK(!game.flawlessBonus);
  CHECK(game.points == 0);
  CHECK(game.levelPoints == 0);
}

static void TestClearBonus(void) {
  InitGame(&game);
  KillAllEnemies(&game);
  game.player.health = 50; // got hit
  ReachExit(&game);
  CHECK(game.clearBonus);
  CHECK(!game.flawlessBonus);
  CHECK(game.points == CLEAR_BONUS);
  CHECK(game.levelPoints == CLEAR_BONUS);
}

static void TestFlawlessBonus(void) {
  InitGame(&game);
  KillAllEnemies(&game);
  ReachExit(&game);
  CHECK(game.clearBonus);
  CHECK(game.flawlessBonus);
  CHECK(game.points == CLEAR_BONUS + FLAWLESS_BONUS);
}

static void TestNameEntry(void) {
  InitGame(&game);
  ReachExit(&game);

  TypeName(&game, "ab-1");
  CHECK(strcmp(game.playerName, "AB1") == 0); // upper case, no symbols
  UpdateGame(&game, (GameInput){.erase = true});
  CHECK(strcmp(game.playerName, "AB") == 0);
  TypeName(&game, "cdefghijklmnop");
  CHECK(strlen(game.playerName) == RANKING_NAME_LENGTH);

  game.ranking = (Ranking){0}; // ignore any saved runs
  UpdateGame(&game, (GameInput){.next = true});
  CHECK(game.rankingChanged);
  CHECK(game.rankingPlace == 0);
  CHECK(strcmp(game.ranking.entries[0].name, "ABCDEFGHIJKL") == 0);
  CHECK(game.ranking.entries[0].frames == game.levelFrames);

  // Kept for the next run; an empty name is saved as PLAYER
  InitGame(&game);
  CHECK(strcmp(game.playerName, "ABCDEFGHIJKL") == 0);
  game.playerName[0] = '\0';
  ReachExit(&game);
  game.ranking = (Ranking){0};
  UpdateGame(&game, (GameInput){.next = true});
  CHECK(strcmp(game.ranking.entries[0].name, "PLAYER") == 0);
  game.playerName[0] = '\0';
}

static void TestLevelTimerResets(void) {
  InitGame(&game);
  for (int i = 0; i < 10; i++)
    UpdateGame(&game, (GameInput){0});
  CHECK(game.levelFrames == 10);

  ReachExit(&game);
  int frames = game.levelFrames;
  UpdateGame(&game, (GameInput){0}); // stopped on the ranking screen
  CHECK(game.levelFrames == frames);

  UpdateGame(&game, (GameInput){.next = true});
  UpdateGame(&game, (GameInput){.next = true});
  UpdateGame(&game, (GameInput){.next = true}); // leave the shop
  CHECK(game.level == 1);
  CHECK(game.levelFrames == 0);
  CHECK(game.levelPoints == 0);
}

//------------------------------------------------------------------------------
// Ranking
//------------------------------------------------------------------------------

static RankingEntry Entry(const char *name, int points, int frames) {
  RankingEntry entry = {.points = points, .frames = frames};
  strcpy(entry.name, name);
  return entry;
}

static void TestRankingOrder(void) {
  Ranking ranking = {0};
  CHECK(AddRankingEntry(&ranking, Entry("A", 100, 600)) == 0);
  CHECK(AddRankingEntry(&ranking, Entry("B", 200, 900)) == 0); // more points
  CHECK(AddRankingEntry(&ranking, Entry("C", 100, 300)) == 1); // A but faster
  CHECK(strcmp(ranking.entries[0].name, "B") == 0);
  CHECK(strcmp(ranking.entries[1].name, "C") == 0);
  CHECK(strcmp(ranking.entries[2].name, "A") == 0);

  for (int i = 0; i < RANKING_SIZE; i++)
    AddRankingEntry(&ranking, Entry("X", 50, 100));
  CHECK(ranking.count == RANKING_SIZE);
  CHECK(AddRankingEntry(&ranking, Entry("LAST", 10, 100)) == -1);
  CHECK(AddRankingEntry(&ranking, Entry("TOP", 999, 100)) == 0);
  CHECK(ranking.count == RANKING_SIZE);
  CHECK(strcmp(ranking.entries[RANKING_SIZE - 1].name, "X") == 0);
}

static void TestRankingSaveLoad(void) {
  const char *path = "build/test_ranking.txt";
  Ranking ranking = {0};
  AddRankingEntry(&ranking, Entry("MARY JANE", 300, 1234));
  AddRankingEntry(&ranking, Entry("BOB", 150, 999));
  CHECK(SaveRanking(&ranking, path));

  Ranking loaded;
  CHECK(LoadRanking(&loaded, path));
  CHECK(loaded.count == 2);
  CHECK(strcmp(loaded.entries[0].name, "MARY JANE") == 0); // keeps spaces
  CHECK(loaded.entries[0].points == 300);
  CHECK(loaded.entries[0].frames == 1234);
  CHECK(strcmp(loaded.entries[1].name, "BOB") == 0);
  remove(path);

  CHECK(!LoadRanking(&loaded, path)); // missing file
  CHECK(loaded.count == 0);
}

static void TestDeathAndRestart(void) {
  InitGame(&game);
  game.level = 2;
  game.player.health = 0;

  UpdateGame(&game, (GameInput){0});
  CHECK(game.gameOver);
  CHECK(!game.victory);

  UpdateGame(&game, (GameInput){.restart = true});
  CHECK(!game.gameOver);
  CHECK(game.level == 0);
  CHECK(game.player.health == PLAYER_MAX_HEALTH);
}

static void TestPause(void) {
  InitGame(&game);

  UpdateGame(&game, (GameInput){.pause = true});
  int frames = game.framesCounter;
  UpdateGame(&game, (GameInput){.move = {1, 0}});

  CHECK(game.paused);
  CHECK(game.framesCounter == frames); // nothing moves while paused
}

static int ActiveShoots(const Game *game) {
  int active = 0;
  for (int s = 0; s < MAX_SHOOTS; s++)
    active += game->shoots[s].active;
  return active;
}

static void TestShotgunFiresPellets(void) {
  InitGame(&game);
  game.weapon = WEAPON_SHOTGUN;
  GameInput input = {.mouse = {game.player.position.x + 500,
                               game.player.position.y},
                     .fire = true};

  UpdateGame(&game, input);
  CHECK(ActiveShoots(&game) == WEAPONS[WEAPON_SHOTGUN].pellets);

  UpdateGame(&game, input); // still cooling down
  CHECK(!game.playerFired);
}

static void TestRifleBurst(void) {
  const Weapon *rifle = &WEAPONS[WEAPON_RIFLE];
  InitGame(&game);
  game.weapon = WEAPON_RIFLE;
  GameInput fire = {.mouse = {game.player.position.x + 500,
                              game.player.position.y},
                    .fire = true};
  GameInput release = fire;
  release.fire = false;

  UpdateGame(&game, fire);
  CHECK(game.playerFired);
  CHECK(ActiveShoots(&game) == 1);

  // The second shot follows on its own, without a new sound
  for (int frame = 1; frame <= rifle->burstFrames; frame++) {
    UpdateGame(&game, release);
    CHECK(!game.playerFired);
  }
  CHECK(ActiveShoots(&game) == 2);

  // Holding the trigger fires the next burst only after fireFrames
  int nextPull = 0;
  for (int frame = rifle->burstFrames + 1; frame <= 100 && !nextPull; frame++) {
    UpdateGame(&game, fire);
    if (game.playerFired)
      nextPull = frame;
  }
  CHECK(nextPull == rifle->fireFrames);
}

// Each gun's sound file exists (tests run from the project folder) and its
// burst makes sense.
static void TestWeaponSounds(void) {
  for (int w = 0; w < WEAPON_COUNT; w++) {
    CHECK(FileExists(WEAPONS[w].sound));
    CHECK(WEAPONS[w].burst >= 1);
    CHECK(WEAPONS[w].burst == 1 || WEAPONS[w].burstFrames > 0);
    CHECK((WEAPONS[w].burst - 1) * WEAPONS[w].burstFrames <
          WEAPONS[w].fireFrames);
  }
}

static void TestShop(void) {
  const Weapon *shotgun = &WEAPONS[WEAPON_SHOTGUN];
  InitGame(&game);
  game.levelCleared = true;
  CHECK(game.weapon == WEAPON_PISTOL);

  UpdateGame(&game, (GameInput){.buy = 2}); // can't afford it
  CHECK(!game.owned[WEAPON_SHOTGUN]);
  CHECK(game.weapon == WEAPON_PISTOL);

  game.points = shotgun->price;
  UpdateGame(&game, (GameInput){.buy = 2});
  CHECK(game.owned[WEAPON_SHOTGUN]);
  CHECK(game.weapon == WEAPON_SHOTGUN);
  CHECK(game.points == 0);

  UpdateGame(&game, (GameInput){.buy = 1}); // owned guns are free to equip
  CHECK(game.weapon == WEAPON_PISTOL);
  UpdateGame(&game, (GameInput){.buy = 2});
  CHECK(game.weapon == WEAPON_SHOTGUN);
  CHECK(game.points == 0);
}

static void TestDeathResetsShop(void) {
  InitGame(&game);
  game.points = 100;
  game.owned[WEAPON_SHOTGUN] = true;
  game.weapon = WEAPON_SHOTGUN;
  game.player.health = 0;

  UpdateGame(&game, (GameInput){0});
  UpdateGame(&game, (GameInput){.restart = true});

  CHECK(game.points == 0);
  CHECK(game.weapon == WEAPON_PISTOL);
  CHECK(game.owned[WEAPON_PISTOL]);
  CHECK(!game.owned[WEAPON_SHOTGUN]);
}

//------------------------------------------------------------------------------
// Settings, menu and camera
//------------------------------------------------------------------------------

static void TestSettingsSaveLoad(void) {
  const char *path = "build/test_settings.txt";
  Settings settings = {{1280, 720}, false, 1.75f};
  CHECK(SaveSettings(&settings, path));

  Settings loaded = DefaultSettings(1920, 1080);
  CHECK(LoadSettings(&loaded, path));
  CHECK(loaded.resolution.width == 1280 && loaded.resolution.height == 720);
  CHECK(!loaded.fullscreen);
  CHECK(FloatEquals(loaded.sensitivity, 1.75f));
  remove(path);

  loaded = DefaultSettings(1920, 1080);
  CHECK(!LoadSettings(&loaded, path)); // missing file keeps the defaults
  CHECK(loaded.fullscreen && loaded.resolution.width == 1920);

  // Broken values keep the defaults, sensitivity is kept in range
  CHECK(SaveFileText(path, "width -5\nsensitivity 99\njunk\n"));
  loaded = DefaultSettings(1920, 1080);
  CHECK(LoadSettings(&loaded, path));
  CHECK(loaded.resolution.width == 1920);
  CHECK(FloatEquals(loaded.sensitivity, SENSITIVITY_MAX));
  remove(path);
}

static void TestAvailableResolutions(void) {
  Resolution list[MAX_RESOLUTIONS];
  int count = AvailableResolutions(1512, 982, list); // a MacBook screen
  CHECK(count >= 2);
  bool hasNative = false;
  for (int i = 0; i < count; i++) {
    CHECK(list[i].width <= 1512 && list[i].height <= 982);
    hasNative |= list[i].width == 1512 && list[i].height == 982;
    if (i > 0)
      CHECK(list[i].width >= list[i - 1].width);
  }
  CHECK(hasNative);

  count = AvailableResolutions(1920, 1080, list); // native is in the table
  int found = 0;
  for (int i = 0; i < count; i++)
    found += list[i].width == 1920 && list[i].height == 1080;
  CHECK(found == 1);
}

static Menu OptionsMenu(Settings settings) {
  static const Resolution resolutions[] = {{1280, 720}, {1920, 1080}};
  Menu menu;
  OpenMenu(&menu, settings, resolutions, 2);
  UpdateMenu(&menu, (MenuInput){.down = true});    // OPTIONS
  UpdateMenu(&menu, (MenuInput){.confirm = true}); // open it
  return menu;
}

static void TestMenuNavigation(void) {
  Settings settings = {{1920, 1080}, true, 1.0f};
  Menu menu;
  OpenMenu(&menu, settings, NULL, 0);
  CHECK(menu.open && menu.screen == MENU_MAIN);
  CHECK(UpdateMenu(&menu, (MenuInput){.back = true}) == MENU_RESUME);
  CHECK(UpdateMenu(&menu, (MenuInput){.up = true}) == MENU_NONE); // wraps
  CHECK(UpdateMenu(&menu, (MenuInput){.confirm = true}) == MENU_QUIT);

  menu = OptionsMenu(settings);
  CHECK(menu.screen == MENU_OPTIONS && menu.selected == 0);
  UpdateMenu(&menu, (MenuInput){.right = true}); // resolution wraps around
  CHECK(menu.pending.resolution.width == 1280);
  UpdateMenu(&menu, (MenuInput){.down = true});
  UpdateMenu(&menu, (MenuInput){.left = true}); // fullscreen -> windowed
  CHECK(!menu.pending.fullscreen);
  UpdateMenu(&menu, (MenuInput){.down = true});
  for (int i = 0; i < 20; i++)
    UpdateMenu(&menu, (MenuInput){.right = true});
  CHECK(FloatEquals(menu.pending.sensitivity, SENSITIVITY_MAX));
  for (int i = 0; i < 20; i++)
    UpdateMenu(&menu, (MenuInput){.left = true});
  CHECK(FloatEquals(menu.pending.sensitivity, SENSITIVITY_MIN));

  UpdateMenu(&menu, (MenuInput){.down = true}); // APPLY
  CHECK(UpdateMenu(&menu, (MenuInput){.confirm = true}) == MENU_APPLY);
  CHECK(menu.saved.resolution.width == 1280 && !menu.saved.fullscreen);

  // Back forgets what wasn't applied
  menu = OptionsMenu(settings);
  UpdateMenu(&menu, (MenuInput){.right = true});
  UpdateMenu(&menu, (MenuInput){.back = true});
  CHECK(menu.screen == MENU_MAIN);
  CHECK(menu.pending.resolution.width == 1920);
}

static void TestCameraFillsWithoutShowingMore(void) {
  InitGame(&game);
  Vector2 frames[] = {{1920, 1080}, {1280, 720}, {1440, 900},
                      {1024, 768},  {2560, 1080}, {3840, 2160}};
  for (int i = 0; i < (int)(sizeof frames / sizeof frames[0]); i++) {
    Camera2D camera = GameCamera(&game, frames[i]);
    float width = frames[i].x / camera.zoom;
    float height = frames[i].y / camera.zoom;
    CHECK(width <= SCREEN_WIDTH + 0.01f && height <= SCREEN_HEIGHT + 0.01f);
    CHECK(FloatEquals(width, SCREEN_WIDTH) ||
          FloatEquals(height, SCREEN_HEIGHT));
  }
}

int main(void) {
  SetTraceLogLevel(LOG_WARNING); // keep raylib quiet

  TestMapParsing();
  TestLevelFiles();
  TestDiagonalMoveIsNotFaster();
  TestPlayerBlockedByWalls();
  TestShootPool();
  TestShotStopsAtWall();
  TestHitsToKill();
  TestEnemiesSameSize();
  TestVision();
  TestIdleEnemyStandsStill();
  TestEnemyChasesThenSearches();
  TestEnemyShootsWhenChasing();
  TestHearing();
  TestShotAlertsEnemy();
  TestShotHitsEnemy();
  TestKillGivesPoints();
  TestContactDamage();
  TestEnemyShotHurtsPlayer();
  TestGunshotAlertsEnemiesThatHear();
  TestPlayerOpensDoor();
  TestLevelProgression();
  TestExitWithEnemiesAliveNoBonus();
  TestClearBonus();
  TestFlawlessBonus();
  TestNameEntry();
  TestLevelTimerResets();
  TestRankingOrder();
  TestRankingSaveLoad();
  TestDeathAndRestart();
  TestPause();
  TestShotgunFiresPellets();
  TestRifleBurst();
  TestWeaponSounds();
  TestShop();
  TestDeathResetsShop();
  TestSettingsSaveLoad();
  TestAvailableResolutions();
  TestMenuNavigation();
  TestCameraFillsWithoutShowingMore();

  if (failures > 0) {
    printf("%d check(s) failed\n", failures);
    return 1;
  }
  printf("All tests passed\n");
  return 0;
}
