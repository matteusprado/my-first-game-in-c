// The whole game state and the per-frame update/draw.
#ifndef GAME_H
#define GAME_H

#include "config.h"
#include "enemy.h"
#include "map.h"
#include "player.h"
#include "ranking.h"
#include "raylib.h"
#include "shoot.h"
#include "weapon.h"

// What the player pressed this frame. Filled by main.c, or by hand in tests.
typedef struct GameInput {
  Vector2 move;  // WASD direction, not normalized
  Vector2 mouse; // aim target, in world coordinates
  bool fire;
  bool pause;
  bool restart;
  bool next;  // confirm: save the name, leave the ranking, leave the shop
  int buy;    // shop choice: 0 = none, 1..WEAPON_COUNT
  int typed;  // character typed for the name, 0 = none
  bool erase; // delete the last character of the name
} GameInput;

typedef struct Game {
  Map map;
  Player player;
  Shoot shoots[MAX_SHOOTS];            // fired by the player
  Shoot enemyShoots[MAX_ENEMY_SHOOTS]; // fired by enemies at the player
  Enemy enemies[MAX_ENEMIES];
  int enemyCount; // enemies used in this level (from the map)
  int level;      // 0-based index into LEVELS
  int framesCounter;
  int levelFrames; // time spent on this level
  int levelBannerFrames;
  int points;      // earned by killing zombies and bonuses, spent in the shop
  int levelPoints; // earned on this level, for the ranking
  WeaponId weapon;
  bool owned[WEAPON_COUNT];
  bool clearBonus;    // every zombie was dead at the exit
  bool flawlessBonus; // ...and the player was never hit
  bool levelComplete; // reached the exit: name entry, then the ranking
  bool nameSubmitted; // the ranking is showing
  char playerName[RANKING_NAME_LENGTH + 1]; // kept between levels
  Ranking ranking; // of the current level
  int rankingPlace; // where this run landed, -1 = not in the top
  bool levelCleared; // waiting in the shop between levels
  bool paused;
  bool gameOver;
  bool victory;
  bool doorOpened;
  bool playerFired; // a trigger pull, not each volley of a burst
  bool enemyFired;
  bool rankingChanged; // main.c saves it to RankingPath(level)
} Game;

// Textures, loaded by main.c. Kept out of Game so tests need no window.
typedef struct Assets {
  Texture2D player;
  Texture2D zombie;
  MapTextures tiles;
  Sound doorOpen;
  Sound gunShots[WEAPON_COUNT][SHOOT_SOUND_VOICES]; // enemies use the pistol's
} Assets;

// Start a new game from level 1.
void InitGame(Game *game);

// Load the map and ranking for game->level, place the player and enemies,
// refill health.
void StartLevel(Game *game);

void UpdateGame(Game *game, GameInput input);

// Enemies still alive in this level.
int EnemiesAlive(const Game *game);

// Camera for a picture of 'frame' pixels that follows the player without
// showing outside the map. It zooms so the picture is filled but never shows
// more than SCREEN_WIDTH x SCREEN_HEIGHT of the world.
Camera2D GameCamera(const Game *game, Vector2 frame);

// The map and everything on it, for a picture of 'frame' pixels. Must be
// called between BeginDrawing() and EndDrawing(). The HUD is drawn apart.
void DrawGame(const Game *game, Assets assets, Vector2 frame);

#endif
