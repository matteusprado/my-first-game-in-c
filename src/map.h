// The level map: a grid of tiles loaded from a text file in assets/maps/.
// Also answers "can I move here?" and "can I see there?" questions.
#ifndef MAP_H
#define MAP_H

#include "config.h"
#include "enemy.h"
#include "raylib.h"

typedef enum Tile {
  TILE_WOOD,
  TILE_CONCRETE,
  TILE_GRASS,
  TILE_WALL,
  TILE_CRATE,
  TILE_DOOR,      // closed: blocks movement and sight
  TILE_DOOR_OPEN, // opened by the player, stays open
  TILE_EXIT,      // reach it to finish the level
} Tile;

typedef struct EnemySpawn {
  EnemyType type;
  Vector2 position;
} EnemySpawn;

typedef struct Map {
  int width; // in tiles
  int height;
  Tile tiles[MAP_MAX_HEIGHT][MAP_MAX_WIDTH];  // [y][x]
  Tile floors[MAP_MAX_HEIGHT][MAP_MAX_WIDTH]; // floor drawn under crates/doors
  Vector2 playerStart;
  Vector2 exit; // center of the exit tile
  bool hasExit;
  int spawnCount;
  EnemySpawn spawns[MAX_ENEMIES];
} Map;

typedef struct MapTextures {
  Texture2D wood;
  Texture2D concrete;
  Texture2D grass;
  Texture2D door;
  Texture2D crate;
} MapTextures;

// Parse a map from text, one character per tile (legend in README.md).
// Returns false if the text has no player start.
bool LoadMapFromText(Map *map, const char *text);

// Load a map file. On failure logs an error and makes an empty walled room.
bool LoadMap(Map *map, const char *path);

// Walls, crates and closed doors block movement, shots and sight.
bool IsSolid(Tile tile);

// Tile under a world position. Outside the map counts as wall.
Tile GetTileAt(const Map *map, Vector2 position);

// Center of a tile in world coordinates.
Vector2 TileCenter(int x, int y);

// Map size in pixels.
Vector2 MapSize(const Map *map);

// Move a circle by 'delta', one axis at a time, so it slides along walls.
void MoveCircle(const Map *map, Vector2 *position, Vector2 delta,
                float radius);

// True if no solid tile is between 'from' and 'to'.
bool HasLineOfSight(const Map *map, Vector2 from, Vector2 to);

// Distance from 'from' to the first solid tile in direction 'angle'
// (degrees), at most 'maxDistance'.
float CastRay(const Map *map, Vector2 from, float angle, float maxDistance);

// Open any closed door the circle touches.
bool OpenDoorsTouching(Map *map, Vector2 position, float radius);

// Draw the tiles inside 'view' (world coordinates).
void DrawMap(const Map *map, MapTextures textures, Rectangle view);

#endif
