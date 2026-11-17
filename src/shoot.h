// Shots fired by the player or by enemies. Each side has a fixed pool of
// slots (MAX_SHOOTS / MAX_ENEMY_SHOOTS): firing reuses a free slot.
#ifndef SHOOT_H
#define SHOOT_H

#include "config.h"
#include "map.h"
#include "raylib.h"

typedef struct Shoot {
  Vector2 position;
  Vector2 speed;
  float damage; // health the target loses when hit
  bool active;
} Shoot;

void ClearShoots(Shoot *shoots, int count);

// Fire from 'from' towards 'direction' (normalized). Returns false if all
// 'count' slots are in use.
bool FireShoot(Shoot *shoots, int count, Vector2 from, Vector2 direction,
               float speed, float damage);

// Move active shots and free the ones that hit a wall or left the map.
void UpdateShoots(Shoot *shoots, int count, const Map *map);

void DrawShoots(const Shoot *shoots, int count, Color color);

#endif
