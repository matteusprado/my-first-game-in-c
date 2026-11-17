// Unit tests for the game logic. No window is opened: only Init/Update
// functions run, with input built by hand. Run with `make test` (from the
// project folder, so the level files in assets/maps/ are found).
#include <math.h>
#include <stdio.h>

#include "game.h"
#include "level.h"
#include "raymath.h"

static int failures = 0;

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
    int starts = 0;
    for (const char *c = text; *c; c++)
      starts += (*c == 'P');
    UnloadFileText(text);
    CHECK(starts == 1);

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
    Camera2D camera = GameCamera(&game);
    Rectangle view = {camera.target.x - camera.offset.x,
                      camera.target.y - camera.offset.y, SCREEN_WIDTH,
                      SCREEN_HEIGHT};
    for (int e = 0; e < game.enemyCount; e++) {
      const Enemy *enemy = &game.enemies[e];
      CHECK(!CheckCollisionCircleRec(enemy->position, enemy->radius, view));
    }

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
  return FireShoot(shoots, MAX_SHOOTS, from, (Vector2){1, 0}, SHOOT_SPEED,
                   PLAYER_SHOT_DAMAGE);
}

static void TestShootPool(void) {
  LoadTestMap();
  Shoot shoots[MAX_SHOOTS];
  ClearShoots(shoots, MAX_SHOOTS);
  Vector2 from = TileCenter(2, 2);

  for (int i = 0; i < MAX_SHOOTS; i++)
    CHECK(FireRight(shoots, from));
  CHECK(!FireRight(shoots, from)); // pool is full
  CHECK(FloatEquals(shoots[0].damage, PLAYER_SHOT_DAMAGE));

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
    DamageEnemy(&enemy, PLAYER_SHOT_DAMAGE);
    hits++;
  }
  return hits;
}

static void TestHitsToKill(void) {
  CHECK(HitsToKill(ENEMY_SMALL) == 3);
  CHECK(HitsToKill(ENEMY_BIG) == 7);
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
      Vector2Add(PlayerGunTip(&game.player), (Vector2){SHOOT_SPEED, 0});

  UpdateGame(&game, input);

  CHECK(FloatEquals(enemy->health, SMALL_ENEMY_HEALTH - PLAYER_SHOT_DAMAGE));
  CHECK(!game.shoots[0].active); // the shot was used up
  CHECK(enemy->state != ENEMY_IDLE); // and the enemy noticed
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

    CHECK(game.level == level);
    CHECK(game.player.health == PLAYER_MAX_HEALTH); // refilled
    CHECK(Vector2Equals(game.player.position, game.map.playerStart));
    CHECK(EnemiesAlive(&game) == game.map.spawnCount);
    CHECK(game.enemyCount > previousCount); // more zombies every level
  }

  KillAllEnemies(&game);
  UpdateGame(&game, (GameInput){0});
  CHECK(game.gameOver);
  CHECK(game.victory);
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
  TestContactDamage();
  TestEnemyShotHurtsPlayer();
  TestGunshotAlertsEnemiesThatHear();
  TestPlayerOpensDoor();
  TestLevelProgression();
  TestDeathAndRestart();
  TestPause();

  if (failures > 0) {
    printf("%d check(s) failed\n", failures);
    return 1;
  }
  printf("All tests passed\n");
  return 0;
}
