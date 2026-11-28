// Zombies: stand still until they see the player, then chase and shoot. When
// they lose sight they walk to where they last saw the player, then look
// around. Gunshots they hear make them come looking too.
#ifndef ENEMY_H
#define ENEMY_H

#include <stdbool.h>

#include "raylib.h"

struct Map; // from map.h (map.h includes this file, so no #include here)

typedef enum EnemyType { ENEMY_BIG, ENEMY_SMALL } EnemyType;

typedef enum EnemyState {
  ENEMY_IDLE,   // standing still, looking around
  ENEMY_CHASE,  // sees the player
  ENEMY_SEARCH, // walking to where it last saw the player
} EnemyState;

typedef struct Enemy {
  EnemyType type;
  EnemyState state;
  Vector2 position;
  Vector2 lastSeen; // where the player was last seen
  float speed;
  float radius;
  float health;
  float maxHealth;
  float contactDamage; // player health lost when touching the player
  float shotDamage;    // player health lost per shot it fires
  int fireFrames;      // frames between shots
  int fireCooldown;    // frames until the next shot
  int points;          // points given to the player after killing the enemy
  float rotation;      // degrees, where it is facing
  float baseRotation;  // idle enemies look around this direction
  float idleTimer;
  int stuckFrames; // frames searching without getting closer
  bool active;     // false = dead or not used in this level
} Enemy;

// Set up an enemy of 'type' at 'position', facing a random direction.
void InitEnemy(Enemy *enemy, EnemyType type, Vector2 position,
               float speedMultiplier);

// Is 'target' inside the vision cone and not hidden behind a wall?
bool EnemyCanSee(const Enemy *enemy, Vector2 target, const struct Map *map);

// One frame of thinking and moving. Returns true when it fires at the player
// this frame (the caller creates the shot from EnemyGunTip()).
bool UpdateEnemy(Enemy *enemy, Vector2 playerPosition, const struct Map *map);

// Where its shots come out.
Vector2 EnemyGunTip(const Enemy *enemy);

// Lose 'damage' health; dies when health runs out.
void DamageEnemy(Enemy *enemy, float damage);

// Is a gunshot at 'shotFrom' close enough to hear? Walls halve the range.
bool EnemyHearsShot(const Enemy *enemy, Vector2 shotFrom,
                    const struct Map *map);

// Make the enemy go look at 'position' (when it gets shot or hears a shot).
void AlertEnemy(Enemy *enemy, Vector2 position);

// The see-through cone in front of the enemy, cut off at walls.
void DrawEnemyVision(const Enemy *enemy, const struct Map *map);

void DrawEnemy(const Enemy *enemy, Texture2D texture);

#endif
