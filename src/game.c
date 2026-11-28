#include "game.h"

#include <ctype.h>
#include <math.h>
#include <string.h>

#include "level.h"
#include "raymath.h"

void InitGame(Game *game) {
  char name[sizeof game->playerName]; // kept when playing again
  strcpy(name, game->playerName);
  *game = (Game){0}; // no points, pistol equipped
  strcpy(game->playerName, name);
  game->owned[WEAPON_PISTOL] = true;
  StartLevel(game);
}

void StartLevel(Game *game) {
  const Level *level = &LEVELS[game->level];

  LoadMap(&game->map, level->mapFile);
  InitPlayer(&game->player, game->map.playerStart); // full health, at the start
  LoadRanking(&game->ranking, RankingPath(game->level));
  game->levelFrames = 0;
  game->levelPoints = 0;
  game->clearBonus = false;
  game->flawlessBonus = false;
  game->levelComplete = false;
  game->nameSubmitted = false;
  game->rankingPlace = -1;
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
        if (!enemy->active) { // that shot killed it
          game->points += enemy->points;
          game->levelPoints += enemy->points;
        }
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

// One volley of the equipped weapon: one shot per pellet, fanned out around
// the aim. Enemies close enough hear it.
static void FireVolley(Game *game) {
  Player *player = &game->player;
  const Weapon *weapon = &WEAPONS[game->weapon];
  for (int p = 0; p < weapon->pellets; p++) {
    float angle = (p - (weapon->pellets - 1) / 2.0f) * weapon->spread;
    Vector2 direction = Vector2Rotate(player->aim, angle * DEG2RAD);
    FireShoot(game->shoots, MAX_SHOOTS, PlayerGunTip(player), direction,
              weapon->shotSpeed, weapon->damage);
  }
  AlertEnemiesThatHear(game);
}

// Pull the trigger: the first volley now, the rest of the burst (if any) in
// the next frames. Returns false while the gun is cooling down.
static bool PlayerFire(Game *game) {
  Player *player = &game->player;
  if (player->fireCooldown > 0)
    return false;

  const Weapon *weapon = &WEAPONS[game->weapon];
  FireVolley(game);
  player->fireCooldown = weapon->fireFrames;
  player->burstLeft = weapon->burst - 1;
  player->burstTimer = weapon->burstFrames;
  return true;
}

// Fire the rest of a burst, even if the trigger was released.
static void ContinueBurst(Game *game) {
  Player *player = &game->player;
  if (player->burstLeft <= 0)
    return;

  if (--player->burstTimer <= 0) {
    FireVolley(game);
    player->burstLeft--;
    player->burstTimer = WEAPONS[game->weapon].burstFrames;
  }
}

static void EnemyFire(Game *game, const Enemy *enemy) {
  Vector2 from = EnemyGunTip(enemy);
  Vector2 direction =
      Vector2Normalize(Vector2Subtract(game->player.position, from));

  if (FireShoot(game->enemyShoots, MAX_ENEMY_SHOOTS, from, direction,
                ENEMY_SHOOT_SPEED, enemy->shotDamage))
    game->enemyFired = true;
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

// Buy the weapon if not owned yet and affordable, then equip it if owned.
static void ChooseWeapon(Game *game, WeaponId id) {
  const Weapon *weapon = &WEAPONS[id];
  if (!game->owned[id] && game->points >= weapon->price) {
    game->points -= weapon->price;
    game->owned[id] = true;
  }
  if (game->owned[id])
    game->weapon = id;
}

int EnemiesAlive(const Game *game) {
  int alive = 0;
  for (int e = 0; e < game->enemyCount; e++)
    alive += game->enemies[e].active;
  return alive;
}

static void AddPoints(Game *game, int points) {
  game->points += points;
  game->levelPoints += points;
}

// Game over when the player dies; the level is done when the player reaches
// the exit, with bonuses for killing every zombie first.
static void CheckLevelEnd(Game *game) {
  if (game->player.health <= 0) {
    game->gameOver = true;
    return;
  }
  if (GetTileAt(&game->map, game->player.position) != TILE_EXIT)
    return;

  if (EnemiesAlive(game) == 0) {
    game->clearBonus = true;
    AddPoints(game, CLEAR_BONUS);
    if (game->player.health >= PLAYER_MAX_HEALTH) {
      game->flawlessBonus = true;
      AddPoints(game, FLAWLESS_BONUS);
    }
  }
  game->levelComplete = true;
}

// Letters, digits and spaces, up to RANKING_NAME_LENGTH
static void TypeName(Game *game, int typed, bool erase) {
  size_t length = strlen(game->playerName);
  if (erase && length > 0)
    game->playerName[length - 1] = '\0';
  if (typed > 0 && typed < 128 && (isalnum(typed) || typed == ' ') &&
      length < RANKING_NAME_LENGTH) {
    game->playerName[length] = (char)toupper(typed);
    game->playerName[length + 1] = '\0';
  }
}

static void SubmitName(Game *game) {
  RankingEntry entry = {.points = game->levelPoints,
                        .frames = game->levelFrames};
  bool blank = strspn(game->playerName, " ") == strlen(game->playerName);
  strcpy(entry.name, blank ? "PLAYER" : game->playerName);
  game->rankingPlace = AddRankingEntry(&game->ranking, entry);
  game->nameSubmitted = true;
  game->rankingChanged = true;
}

// After the exit: type a name, see the ranking, then the shop (or the end).
static void UpdateLevelComplete(Game *game, GameInput input) {
  if (!game->nameSubmitted) {
    TypeName(game, input.typed, input.erase);
    if (input.next)
      SubmitName(game);
    return;
  }
  if (!input.next)
    return;

  game->levelComplete = false;
  if (game->level < MAX_LEVELS - 1) {
    game->levelCleared = true;
  } else {
    game->victory = true;
    game->gameOver = true;
  }
}

void UpdateGame(Game *game, GameInput input) {
  game->doorOpened = false;
  game->playerFired = false;
  game->enemyFired = false;
  game->rankingChanged = false;
  if (game->gameOver) {
    if (input.restart)
      InitGame(game);
    return;
  }

  if (game->levelComplete) {
    UpdateLevelComplete(game, input);
    return;
  }

  if (game->levelCleared) {
    if (input.buy > 0 && input.buy <= WEAPON_COUNT)
      ChooseWeapon(game, input.buy - 1);
    if (input.next) {
      game->levelCleared = false;
      game->level++;
      StartLevel(game);
    }
    return;
  }

  if (input.pause)
    game->paused = !game->paused;
  if (game->paused)
    return;

  game->framesCounter++;
  game->levelFrames++;
  if (game->levelBannerFrames > 0)
    game->levelBannerFrames--;

  UpdatePlayer(&game->player, input.move, input.mouse, &game->map);
  // A bit more than the radius: walls stop the player just before the door
  game->doorOpened = OpenDoorsTouching(&game->map, game->player.position,
                                       PLAYER_RADIUS + PLAYER_SPEED + 1);

  ContinueBurst(game);
  if (input.fire && PlayerFire(game))
    game->playerFired = true;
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

Camera2D GameCamera(const Game *game, Vector2 frame) {
  float zoom = fmaxf(frame.x / SCREEN_WIDTH, frame.y / SCREEN_HEIGHT);
  Vector2 mapSize = MapSize(&game->map);
  Vector2 half = {frame.x / zoom / 2, frame.y / zoom / 2}; // in the world

  // Keep the view inside the map (if the map is smaller, center it)
  Vector2 target = game->player.position;
  target.x = (mapSize.x > 2 * half.x)
                 ? Clamp(target.x, half.x, mapSize.x - half.x)
                 : mapSize.x / 2;
  target.y = (mapSize.y > 2 * half.y)
                 ? Clamp(target.y, half.y, mapSize.y - half.y)
                 : mapSize.y / 2;

  // Whole pixels avoid thin gaps between tiles
  target = (Vector2){roundf(target.x), roundf(target.y)};
  return (Camera2D){.offset = {frame.x / 2, frame.y / 2},
                    .target = target,
                    .zoom = zoom};
}

void DrawGame(const Game *game, Assets assets, Vector2 frame) {
  ClearBackground(BLACK);
  if (game->gameOver)
    return;

  Camera2D camera = GameCamera(game, frame);
  Vector2 size = {frame.x / camera.zoom, frame.y / camera.zoom};
  Rectangle view = {camera.target.x - size.x / 2,
                    camera.target.y - size.y / 2, size.x, size.y};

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
