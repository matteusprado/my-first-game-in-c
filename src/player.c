#include "player.h"

#include <math.h>

#include "config.h"
#include "draw.h"
#include "raymath.h"

// The sprite faces right. It rotates around the middle of the body, not the
// middle of the image, because the gun sticks out to the right.
static const Vector2 SPRITE_ORIGIN = {17, 21.5f};

void InitPlayer(Player *player, Vector2 position) {
  player->position = position;
  player->aim = (Vector2){0, -1};
  player->health = PLAYER_MAX_HEALTH;
  player->invincibleFrames = 0;
  player->fireCooldown = 0;
  player->burstLeft = 0;
  player->burstTimer = 0;
}

void UpdatePlayer(Player *player, Vector2 move, Vector2 target,
                  const Map *map) {
  // Normalize so diagonal movement isn't faster
  Vector2 velocity = Vector2Scale(Vector2Normalize(move), PLAYER_SPEED);
  MoveCircle(map, &player->position, velocity, PLAYER_RADIUS);

  player->aim = Vector2Normalize(Vector2Subtract(target, player->position));

  if (player->invincibleFrames > 0)
    player->invincibleFrames--;
  if (player->fireCooldown > 0)
    player->fireCooldown--;
}

bool HurtPlayer(Player *player, float damage) {
  if (player->invincibleFrames > 0)
    return false;

  player->health -= damage;
  player->invincibleFrames = PLAYER_INVINCIBLE_FRAMES;
  return true;
}

Vector2 PlayerGunTip(const Player *player) {
  return Vector2Add(player->position,
                    Vector2Scale(player->aim, PLAYER_RADIUS + 8));
}

void DrawPlayer(const Player *player, Texture2D texture) {
  // Blink while invincible: hidden every other 5 frames
  if (player->invincibleFrames / 5 % 2 != 0)
    return;

  float rotation = atan2f(player->aim.y, player->aim.x) * RAD2DEG;
  DrawSpriteRotated(texture, player->position, SPRITE_ORIGIN, rotation, 1.0f,
                    WHITE);
}
