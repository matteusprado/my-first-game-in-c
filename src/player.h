// The player: moves with WASD, aims at the mouse, gets hurt by enemies.
#ifndef PLAYER_H
#define PLAYER_H

#include "map.h"
#include "raylib.h"

typedef struct Player {
  Vector2 position;
  Vector2 aim; // normalized direction the player is facing
  float health;
  int invincibleFrames; // while > 0, the player can't be hurt
  int fireCooldown;     // frames until the gun can fire again
  int burstLeft;        // volleys still to fire in this trigger pull
  int burstTimer;       // frames until the next volley of the burst
} Player;

void InitPlayer(Player *player, Vector2 position);

// Move one frame in the 'move' direction (any length, it gets normalized),
// without walking through walls, and aim at 'target' (world coordinates).
void UpdatePlayer(Player *player, Vector2 move, Vector2 target,
                  const Map *map);

// Apply damage unless the player is invincible. Returns true if it was applied.
bool HurtPlayer(Player *player, float damage);

// Where shots come out of the gun.
Vector2 PlayerGunTip(const Player *player);

void DrawPlayer(const Player *player, Texture2D texture);

#endif
