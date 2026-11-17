// The whole game state and the per-frame update/draw.
#ifndef GAME_H
#define GAME_H

#include "config.h"
#include "enemy.h"
#include "map.h"
#include "player.h"
#include "raylib.h"
#include "shoot.h"

// What the player pressed this frame. Filled by main.c, or by hand in tests.
typedef struct GameInput {
  Vector2 move;  // WASD direction, not normalized
  Vector2 mouse; // aim target, in world coordinates
  bool fire;
  bool pause;
  bool restart;
} GameInput;

typedef struct Game {
  Map map;
  Player player;
  Shoot shoots[MAX_SHOOTS];             // fired by the player
  Shoot enemyShoots[MAX_ENEMY_SHOOTS]; // fired by enemies at the player
  Enemy enemies[MAX_ENEMIES];
  int enemyCount; // enemies used in this level (from the map)
  int level;      // 0-based index into LEVELS
  int framesCounter;
  int levelBannerFrames;
  bool paused;
  bool gameOver;
  bool victory;
  bool doorOpened;
  bool shotFired;
} Game;

// Textures, loaded by main.c. Kept out of Game so tests need no window.
typedef struct Assets {
  Texture2D player;
  Texture2D zombie;
  MapTextures tiles;
  Sound doorOpen;
  Sound shots[SHOOT_SOUND_VOICES];
} Assets;

// Start a new game from level 1.
void InitGame(Game *game);

// Load the map for game->level, place the player and enemies, refill health.
void StartLevel(Game *game);

void UpdateGame(Game *game, GameInput input);

// Enemies still alive in this level.
int EnemiesAlive(const Game *game);

// Camera that follows the player without showing outside the map.
Camera2D GameCamera(const Game *game);

// Must be called between BeginDrawing() and EndDrawing().
void DrawGame(const Game *game, Assets assets);

#endif
