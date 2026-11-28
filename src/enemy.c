#include "enemy.h"

#include <math.h>

#include "config.h"
#include "draw.h"
#include "map.h"
#include "raymath.h"

// The sprite faces right and rotates around the middle of the body.
static const Vector2 SPRITE_ORIGIN = {17, 21.5f};
#define SPRITE_BODY_WIDTH 35.0f // used to scale the sprite to the radius

typedef struct EnemyStats {
  float health;
  float speed;
  float contactDamage;
  float shotDamage;
  int fireFrames;
  int points;
  Color tint;
} EnemyStats;

static const EnemyStats STATS[] = {
    [ENEMY_BIG] = {BIG_ENEMY_HEALTH,
                   BIG_ENEMY_SPEED,
                   BIG_ENEMY_CONTACT_DAMAGE,
                   BIG_ENEMY_SHOT_DAMAGE,
                   BIG_ENEMY_FIRE_FRAMES,
                   BIG_ENEMY_POINTS,
                   {255, 170, 170, 255}}, // reddish
    [ENEMY_SMALL] = {SMALL_ENEMY_HEALTH,
                     SMALL_ENEMY_SPEED,
                     SMALL_ENEMY_CONTACT_DAMAGE,
                     SMALL_ENEMY_SHOT_DAMAGE,
                     SMALL_ENEMY_FIRE_FRAMES,
                     SMALL_ENEMY_POINTS,
                     {255, 255, 255, 255}},
};

// Vision cone colors per state
static const Color VISION_COLORS[] = {
    [ENEMY_IDLE] = {253, 249, 0, 50},   // yellow
    [ENEMY_CHASE] = {230, 41, 55, 70},  // red
    [ENEMY_SEARCH] = {255, 161, 0, 60}, // orange
};

void InitEnemy(Enemy *enemy, EnemyType type, Vector2 position,
               float speedMultiplier) {
  const EnemyStats *stats = &STATS[type];

  *enemy = (Enemy){0};
  enemy->type = type;
  enemy->state = ENEMY_IDLE;
  enemy->position = position;
  enemy->radius = ENEMY_RADIUS;
  enemy->speed = stats->speed * speedMultiplier;
  enemy->health = stats->health;
  enemy->maxHealth = stats->health;
  enemy->contactDamage = stats->contactDamage;
  enemy->shotDamage = stats->shotDamage;
  enemy->fireFrames = stats->fireFrames;
  enemy->points = stats->points;
  enemy->rotation = (float)GetRandomValue(0, 3) * 90; // face a random side
  enemy->baseRotation = enemy->rotation;
  enemy->idleTimer = (float)GetRandomValue(0, 100); // don't all look in sync
  enemy->active = true;
}

// Angle (degrees) from the enemy to a point
static float AngleTo(const Enemy *enemy, Vector2 point) {
  Vector2 to = Vector2Subtract(point, enemy->position);
  return atan2f(to.y, to.x) * RAD2DEG;
}

// Difference between two angles, from -180 to 180
static float AngleDifference(float a, float b) {
  return Wrap(a - b, -180.0f, 180.0f);
}

bool EnemyCanSee(const Enemy *enemy, Vector2 target, const Map *map) {
  if (Vector2Distance(enemy->position, target) > VISION_RANGE)
    return false;
  if (fabsf(AngleDifference(AngleTo(enemy, target), enemy->rotation)) >
      VISION_HALF_ANGLE)
    return false;
  return HasLineOfSight(map, enemy->position, target);
}

// Step towards 'target' without walking through walls.
static void MoveTowards(Enemy *enemy, Vector2 target, const Map *map) {
  Vector2 to = Vector2Subtract(target, enemy->position);
  float distance = Vector2Length(to);
  float step = fminf(enemy->speed, distance); // don't overshoot
  if (distance > 0) {
    MoveCircle(map, &enemy->position, Vector2Scale(to, step / distance),
               enemy->radius);
    enemy->rotation = atan2f(to.y, to.x) * RAD2DEG;
  }
}

bool UpdateEnemy(Enemy *enemy, Vector2 playerPosition, const Map *map) {
  if (!enemy->active)
    return false;

  if (EnemyCanSee(enemy, playerPosition, map)) {
    if (enemy->state != ENEMY_CHASE)
      enemy->fireCooldown = ENEMY_REACTION_FRAMES; // just spotted: aim first
    enemy->state = ENEMY_CHASE;
    enemy->lastSeen = playerPosition;
  } else if (enemy->state == ENEMY_CHASE) {
    enemy->state = ENEMY_SEARCH; // lost sight: go where it was last seen
    enemy->stuckFrames = 0;
  }

  switch (enemy->state) {
  case ENEMY_CHASE:
    MoveTowards(enemy, playerPosition, map);
    if (--enemy->fireCooldown <= 0) {
      enemy->fireCooldown = enemy->fireFrames;
      return true;
    }
    break;

  case ENEMY_SEARCH: {
    float before = Vector2Distance(enemy->position, enemy->lastSeen);
    MoveTowards(enemy, enemy->lastSeen, map);
    float after = Vector2Distance(enemy->position, enemy->lastSeen);

    // Blocked by a wall: count frames without getting closer
    enemy->stuckFrames = (after < before - 0.1f) ? 0 : enemy->stuckFrames + 1;

    if (after < 4.0f || enemy->stuckFrames > SEARCH_GIVE_UP_FRAMES) {
      enemy->state = ENEMY_IDLE;
      enemy->baseRotation = enemy->rotation;
      enemy->idleTimer = 0;
    }
    break;
  }

  case ENEMY_IDLE:
    // Stand still and look left and right
    enemy->idleTimer += 1;
    enemy->rotation =
        enemy->baseRotation +
        sinf(enemy->idleTimer * IDLE_LOOK_SPEED) * IDLE_LOOK_ANGLE;
    break;
  }
  return false;
}

Vector2 EnemyGunTip(const Enemy *enemy) {
  Vector2 facing = {cosf(enemy->rotation * DEG2RAD),
                    sinf(enemy->rotation * DEG2RAD)};
  return Vector2Add(enemy->position, Vector2Scale(facing, enemy->radius + 6));
}

void DamageEnemy(Enemy *enemy, float damage) {
  enemy->health -= damage;
  if (enemy->health <= 0)
    enemy->active = false;
}

bool EnemyHearsShot(const Enemy *enemy, Vector2 shotFrom, const Map *map) {
  if (!enemy->active)
    return false;
  float range = HasLineOfSight(map, enemy->position, shotFrom)
                    ? HEARING_RANGE
                    : HEARING_RANGE / 2; // muffled by walls
  return Vector2Distance(enemy->position, shotFrom) <= range;
}

void AlertEnemy(Enemy *enemy, Vector2 position) {
  if (enemy->state == ENEMY_CHASE)
    return;
  enemy->state = ENEMY_SEARCH;
  enemy->lastSeen = position;
  enemy->stuckFrames = 0;
  enemy->rotation = AngleTo(enemy, position);
}

void DrawEnemyVision(const Enemy *enemy, const Map *map) {
  if (!enemy->active)
    return;

  // A fan of rays; each ray stops at the first wall it hits
  Vector2 points[VISION_RAYS + 1];
  float start = enemy->rotation - VISION_HALF_ANGLE;
  float step = 2 * VISION_HALF_ANGLE / VISION_RAYS;

  for (int i = 0; i <= VISION_RAYS; i++) {
    float angle = start + step * i;
    float length = CastRay(map, enemy->position, angle, VISION_RANGE);
    points[i] = Vector2Add(
        enemy->position,
        Vector2Scale((Vector2){cosf(angle * DEG2RAD), sinf(angle * DEG2RAD)},
                     length));
  }

  Color color = VISION_COLORS[enemy->state];
  for (int i = 0; i < VISION_RAYS; i++)
    DrawTriangle(enemy->position, points[i + 1], points[i], color);
}

void DrawEnemy(const Enemy *enemy, Texture2D texture) {
  if (!enemy->active)
    return;

  float scale = enemy->radius * 2 / SPRITE_BODY_WIDTH;
  DrawSpriteRotated(texture, enemy->position, SPRITE_ORIGIN, enemy->rotation,
                    scale, STATS[enemy->type].tint);

  Vector2 barPosition = {enemy->position.x,
                         enemy->position.y - enemy->radius - 6};
  DrawHealthBar(barPosition, enemy->radius * 2, enemy->health,
                enemy->maxHealth);
}
