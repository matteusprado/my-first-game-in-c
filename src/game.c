#include "game.h"

#include <math.h>

#include "hud.h"
#include "level.h"
#include "raymath.h"

void InitGame(Game *game) {
  *game = (Game){0};
  StartLevel(game);
}

void StartLevel(Game *game) {
  const Level *level = &LEVELS[game->level];

  LoadMap(&game->map, level->mapFile);
  InitPlayer(&game->player, game->map.playerStart); // full health, at the start
  game->levelBannerFrames = LEVEL_BANNER_FRAMES;
  ClearShoots(game->shoots, MAX_SHOOTS);
  ClearShoots(game->enemyShoots, MAX_ENEMY_SHOOTS);

  game->enemyCount = game->map.spawnCount;
  for (int i = 0; i < MAX_ENEMIES; i++)
    game->enemies[i] = (Enemy){0}; // inactive
  for (int i = 0; i < game->enemyCount; i++) {
    const EnemySpawn *spawn = &game->map.spawns[i];
    InitEnemy(&game->enemies[i], spawn->type, spawn->position,
              level->speedMultiplier);
  }
}

static void HandleShootHits(Game *game) {
  for (int s = 0; s < MAX_SHOOTS; s++) {
    Shoot *shoot = &game->shoots[s];

    // A shot hits at most one enemy
    for (int e = 0; e < game->enemyCount && shoot->active; e++) {
      Enemy *enemy = &game->enemies[e];
      if (enemy->active &&
          CheckCollisionCircles(shoot->position, SHOOT_RADIUS, enemy->position,
                                enemy->radius)) {
        shoot->active = false;
        DamageEnemy(enemy, shoot->damage);
        AlertEnemy(enemy, game->player.position);
      }
    }
  }
}

static void HandleEnemyShootHits(Game *game) {
  for (int s = 0; s < MAX_ENEMY_SHOOTS; s++) {
    Shoot *shoot = &game->enemyShoots[s];
    if (shoot->active &&
        CheckCollisionCircles(shoot->position, SHOOT_RADIUS,
                              game->player.position, PLAYER_RADIUS)) {
      shoot->active = false;
      HurtPlayer(&game->player, shoot->damage);
    }
  }
}

// Enemies close enough to hear the player's gunshot come looking.
static void AlertEnemiesThatHear(Game *game) {
  for (int e = 0; e < game->enemyCount; e++) {
    Enemy *enemy = &game->enemies[e];
    if (EnemyHearsShot(enemy, game->player.position, &game->map))
      AlertEnemy(enemy, game->player.position);
  }
}

static void EnemyFire(Game *game, const Enemy *enemy) {
  Vector2 from = EnemyGunTip(enemy);
  Vector2 direction =
      Vector2Normalize(Vector2Subtract(game->player.position, from));

  if (FireShoot(game->enemyShoots, MAX_ENEMY_SHOOTS, from, direction,
                ENEMY_SHOOT_SPEED, enemy->shotDamage))
    game->shotFired = true;
}

static void HandleEnemyContacts(Game *game) {
  for (int e = 0; e < game->enemyCount; e++) {
    Enemy *enemy = &game->enemies[e];
    if (enemy->active &&
        CheckCollisionCircles(game->player.position, PLAYER_RADIUS,
                              enemy->position, enemy->radius))
      HurtPlayer(&game->player, enemy->contactDamage);
  }
}

int EnemiesAlive(const Game *game) {
  int alive = 0;
  for (int e = 0; e < game->enemyCount; e++)
    alive += game->enemies[e].active;
  return alive;
}

// Game over when the player dies; next level when all enemies are dead.
static void CheckLevelEnd(Game *game) {
  if (game->player.health <= 0) {
    game->gameOver = true;
    return;
  }
  if (EnemiesAlive(game) > 0)
    return;

  if (game->level < MAX_LEVELS - 1) {
    game->level++;
    StartLevel(game);
  } else {
    game->victory = true;
    game->gameOver = true;
  }
}

void UpdateGame(Game *game, GameInput input) {
  game->doorOpened = false;
  game->shotFired = false;
  if (game->gameOver) {
    if (input.restart)
      InitGame(game);
    return;
  }

  if (input.pause)
    game->paused = !game->paused;
  if (game->paused)
    return;

  game->framesCounter++;
  if (game->levelBannerFrames > 0)
    game->levelBannerFrames--;

  UpdatePlayer(&game->player, input.move, input.mouse, &game->map);
  // A bit more than the radius: walls stop the player just before the door
  game->doorOpened = OpenDoorsTouching(&game->map, game->player.position,
                                       PLAYER_RADIUS + PLAYER_SPEED + 1);

  if (input.fire &&
      FireShoot(game->shoots, MAX_SHOOTS, PlayerGunTip(&game->player),
                game->player.aim, SHOOT_SPEED, PLAYER_SHOT_DAMAGE)) {
    game->shotFired = true;
    AlertEnemiesThatHear(game);
  }
  UpdateShoots(game->shoots, MAX_SHOOTS, &game->map);
  HandleShootHits(game);

  for (int e = 0; e < game->enemyCount; e++) {
    Enemy *enemy = &game->enemies[e];
    if (UpdateEnemy(enemy, game->player.position, &game->map))
      EnemyFire(game, enemy);
  }
  UpdateShoots(game->enemyShoots, MAX_ENEMY_SHOOTS, &game->map);
  HandleEnemyShootHits(game);
  HandleEnemyContacts(game);

  CheckLevelEnd(game);
}

Camera2D GameCamera(const Game *game) {
  Vector2 mapSize = MapSize(&game->map);
  Vector2 half = {SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f};

  // Keep the view inside the map (if the map is smaller, center it)
  Vector2 target = game->player.position;
  target.x = (mapSize.x > SCREEN_WIDTH)
                 ? Clamp(target.x, half.x, mapSize.x - half.x)
                 : mapSize.x / 2;
  target.y = (mapSize.y > SCREEN_HEIGHT)
                 ? Clamp(target.y, half.y, mapSize.y - half.y)
                 : mapSize.y / 2;

  // Whole pixels avoid thin gaps between tiles
  target = (Vector2){roundf(target.x), roundf(target.y)};
  return (Camera2D){.offset = half, .target = target, .zoom = 1.0f};
}

void DrawGame(const Game *game, Assets assets) {
  ClearBackground(BLACK);

  if (!game->gameOver) {
    Camera2D camera = GameCamera(game);
    Rectangle view = {camera.target.x - camera.offset.x,
                      camera.target.y - camera.offset.y, SCREEN_WIDTH,
                      SCREEN_HEIGHT};

    BeginMode2D(camera);
    DrawMap(&game->map, assets.tiles, view);
    for (int e = 0; e < game->enemyCount; e++)
      DrawEnemyVision(&game->enemies[e], &game->map);
    DrawShoots(game->shoots, MAX_SHOOTS, BLACK);
    DrawShoots(game->enemyShoots, MAX_ENEMY_SHOOTS, ORANGE);
    for (int e = 0; e < game->enemyCount; e++)
      DrawEnemy(&game->enemies[e], assets.zombie);
    DrawPlayer(&game->player, assets.player);
    EndMode2D();
  }

  DrawHud(game);
}
