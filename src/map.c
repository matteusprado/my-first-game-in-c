#include "map.h"

#include <math.h>
#include <stddef.h>

#include "raymath.h"

// Kenney building colors, used to draw walls without a texture
#define WALL_COLOR (Color){71, 71, 71, 255}
#define WALL_EDGE_COLOR (Color){232, 106, 23, 255}
#define WALL_EDGE_SIZE 6

static bool IsFloor(Tile tile) {
  return tile == TILE_WOOD || tile == TILE_CONCRETE || tile == TILE_GRASS;
}

// Tile at grid cell (x, y). Outside the map counts as wall.
static Tile TileAtCell(const Map *map, int x, int y) {
  if (x < 0 || y < 0 || x >= map->width || y >= map->height)
    return TILE_WALL;
  return map->tiles[y][x];
}

static Rectangle CellRect(int x, int y) {
  return (Rectangle){(float)x * TILE_SIZE, (float)y * TILE_SIZE, TILE_SIZE,
                     TILE_SIZE};
}

static void AddSpawn(Map *map, EnemyType type, int x, int y) {
  if (map->spawnCount >= MAX_ENEMIES) {
    TraceLog(LOG_WARNING, "MAP: more than %d enemies, extra ones ignored",
             MAX_ENEMIES);
    return;
  }
  map->spawns[map->spawnCount++] = (EnemySpawn){type, TileCenter(x, y)};
}

// Cells holding P, s or b while parsing: they have no floor of their own yet
static bool markers[MAP_MAX_HEIGHT][MAP_MAX_WIDTH];

static void ClearMarkers(void) {
  for (int y = 0; y < MAP_MAX_HEIGHT; y++)
    for (int x = 0; x < MAP_MAX_WIDTH; x++)
      markers[y][x] = false;
}

static bool HasOwnFloor(const Map *map, int x, int y) {
  return IsFloor(TileAtCell(map, x, y)) && !markers[y][x];
}

// Crates, doors and markers have no floor of their own: borrow one from a
// neighbouring floor tile so a crate outdoors sits on grass.
static void FillFloorsUnderObjects(Map *map) {
  const int dx[] = {-1, 1, 0, 0};
  const int dy[] = {0, 0, -1, 1};

  for (int y = 0; y < map->height; y++) {
    for (int x = 0; x < map->width; x++) {
      map->floors[y][x] = TILE_WOOD;
      if (HasOwnFloor(map, x, y)) {
        map->floors[y][x] = map->tiles[y][x];
        continue;
      }
      for (int i = 0; i < 4; i++) {
        if (HasOwnFloor(map, x + dx[i], y + dy[i])) {
          map->floors[y][x] = map->tiles[y + dy[i]][x + dx[i]];
          break;
        }
      }
    }
  }

  // Markers become plain floor
  for (int y = 0; y < map->height; y++) {
    for (int x = 0; x < map->width; x++) {
      if (markers[y][x])
        map->tiles[y][x] = map->floors[y][x];
    }
  }
}

bool LoadMapFromText(Map *map, const char *text) {
  *map = (Map){0};
  bool hasPlayer = false;
  int rowLength[MAP_MAX_HEIGHT] = {0};
  int x = 0, y = 0;
  ClearMarkers();

  for (const char *c = text; *c != '\0'; c++) {
    if (*c == '\r')
      continue;
    if (*c == '\n') {
      if (x > 0) // skip empty lines
        y++;
      x = 0;
      continue;
    }
    if (x >= MAP_MAX_WIDTH || y >= MAP_MAX_HEIGHT) {
      TraceLog(LOG_WARNING, "MAP: bigger than %dx%d, cut off", MAP_MAX_WIDTH,
               MAP_MAX_HEIGHT);
      break;
    }

    Tile tile = TILE_WOOD;
    switch (*c) {
    case '#':
      tile = TILE_WALL;
      break;
    case '.':
      tile = TILE_WOOD;
      break;
    case ':':
      tile = TILE_CONCRETE;
      break;
    case ',':
      tile = TILE_GRASS;
      break;
    case 'C':
      tile = TILE_CRATE;
      break;
    case 'D':
      tile = TILE_DOOR;
      break;
    case 'P':
      map->playerStart = TileCenter(x, y);
      hasPlayer = true;
      markers[y][x] = true;
      break;
    case 'E':
      tile = TILE_EXIT;
      map->exit = TileCenter(x, y);
      map->hasExit = true;
      break;
    case 's':
      AddSpawn(map, ENEMY_SMALL, x, y);
      markers[y][x] = true;
      break;
    case 'b':
      AddSpawn(map, ENEMY_BIG, x, y);
      markers[y][x] = true;
      break;
    default:
      TraceLog(LOG_WARNING, "MAP: unknown character '%c', using wall", *c);
      tile = TILE_WALL;
      break;
    }

    map->tiles[y][x] = tile;
    x++;
    rowLength[y] = x;
    if (x > map->width)
      map->width = x;
    if (y + 1 > map->height)
      map->height = y + 1;
  }

  // Lines shorter than the widest one are filled with wall
  for (int row = 0; row < map->height; row++) {
    for (int col = rowLength[row]; col < map->width; col++)
      map->tiles[row][col] = TILE_WALL;
  }

  FillFloorsUnderObjects(map);
  return hasPlayer;
}

bool LoadMap(Map *map, const char *path) {
  char *text = LoadFileText(path);
  bool ok = text != NULL && LoadMapFromText(map, text);
  UnloadFileText(text);
  if (ok)
    return true;

  // Fallback so the game still runs: an empty room with walls around it
  TraceLog(LOG_ERROR, "MAP: could not load '%s', using an empty room", path);
  *map = (Map){.width = 16, .height = 10};
  for (int y = 0; y < map->height; y++) {
    for (int x = 0; x < map->width; x++) {
      bool border =
          x == 0 || y == 0 || x == map->width - 1 || y == map->height - 1;
      map->tiles[y][x] = border ? TILE_WALL : TILE_WOOD;
    }
  }
  map->playerStart = TileCenter(map->width / 2, map->height / 2);
  map->tiles[1][map->width - 2] = TILE_EXIT;
  map->exit = TileCenter(map->width - 2, 1);
  map->hasExit = true;
  ClearMarkers();
  FillFloorsUnderObjects(map);
  return false;
}

bool IsSolid(Tile tile) {
  return tile == TILE_WALL || tile == TILE_CRATE || tile == TILE_DOOR;
}

Tile GetTileAt(const Map *map, Vector2 position) {
  return TileAtCell(map, (int)floorf(position.x / TILE_SIZE),
                    (int)floorf(position.y / TILE_SIZE));
}

Vector2 TileCenter(int x, int y) {
  return (Vector2){(x + 0.5f) * TILE_SIZE, (y + 0.5f) * TILE_SIZE};
}

Vector2 MapSize(const Map *map) {
  return (Vector2){(float)map->width * TILE_SIZE,
                   (float)map->height * TILE_SIZE};
}

// Does a circle overlap any tile for which 'test' returns true?
static bool CircleTouchesTile(const Map *map, Vector2 center, float radius,
                              bool (*test)(Tile)) {
  int x0 = (int)floorf((center.x - radius) / TILE_SIZE);
  int x1 = (int)floorf((center.x + radius) / TILE_SIZE);
  int y0 = (int)floorf((center.y - radius) / TILE_SIZE);
  int y1 = (int)floorf((center.y + radius) / TILE_SIZE);

  for (int y = y0; y <= y1; y++) {
    for (int x = x0; x <= x1; x++) {
      if (test(TileAtCell(map, x, y)) &&
          CheckCollisionCircleRec(center, radius, CellRect(x, y)))
        return true;
    }
  }
  return false;
}

void MoveCircle(const Map *map, Vector2 *position, Vector2 delta,
                float radius) {
  Vector2 next = {position->x + delta.x, position->y};
  if (!CircleTouchesTile(map, next, radius, IsSolid))
    *position = next;

  next = (Vector2){position->x, position->y + delta.y};
  if (!CircleTouchesTile(map, next, radius, IsSolid))
    *position = next;
}

bool HasLineOfSight(const Map *map, Vector2 from, Vector2 to) {
  const float step = 8.0f; // check every 8 pixels along the line
  float distance = Vector2Distance(from, to);

  for (float d = step; d < distance; d += step) {
    Vector2 point = Vector2Lerp(from, to, d / distance);
    if (IsSolid(GetTileAt(map, point)))
      return false;
  }
  return true;
}

float CastRay(const Map *map, Vector2 from, float angle, float maxDistance) {
  const float step = 4.0f;
  Vector2 direction = {cosf(angle * DEG2RAD), sinf(angle * DEG2RAD)};

  for (float d = step; d < maxDistance; d += step) {
    Vector2 point = Vector2Add(from, Vector2Scale(direction, d));
    if (IsSolid(GetTileAt(map, point)))
      return d;
  }
  return maxDistance;
}

bool OpenDoorsTouching(Map *map, Vector2 position, float radius) {
  int x0 = (int)floorf((position.x - radius) / TILE_SIZE);
  int x1 = (int)floorf((position.x + radius) / TILE_SIZE);
  int y0 = (int)floorf((position.y - radius) / TILE_SIZE);
  int y1 = (int)floorf((position.y + radius) / TILE_SIZE);
  bool opened = false;
  for (int y = y0; y <= y1; y++) {
    for (int x = x0; x <= x1; x++) {
      if (TileAtCell(map, x, y) == TILE_DOOR &&
          CheckCollisionCircleRec(position, radius, CellRect(x, y))) {
        map->tiles[y][x] = TILE_DOOR_OPEN;
        opened = true;
      }
    }
  }
  return opened;
}

static Texture2D FloorTexture(MapTextures textures, Tile floor) {
  switch (floor) {
  case TILE_CONCRETE:
    return textures.concrete;
  case TILE_GRASS:
    return textures.grass;
  default:
    return textures.wood;
  }
}

// Green square with "EXIT" written on it
static void DrawExit(int x, int y) {
  Rectangle r = CellRect(x, y);
  DrawRectangleRec(r, Fade(GREEN, 0.6f));
  DrawRectangleLinesEx(r, 4, DARKGREEN);
  int width = MeasureText("EXIT", 20);
  DrawText("EXIT", (int)r.x + (TILE_SIZE - width) / 2, (int)r.y + 22, 20,
           WHITE);
}

// Dark block with an orange edge on each side that faces a non-wall tile
static void DrawWall(const Map *map, int x, int y) {
  Rectangle r = CellRect(x, y);
  DrawRectangleRec(r, WALL_COLOR);

  if (TileAtCell(map, x - 1, y) != TILE_WALL)
    DrawRectangle((int)r.x, (int)r.y, WALL_EDGE_SIZE, TILE_SIZE,
                  WALL_EDGE_COLOR);
  if (TileAtCell(map, x + 1, y) != TILE_WALL)
    DrawRectangle((int)r.x + TILE_SIZE - WALL_EDGE_SIZE, (int)r.y,
                  WALL_EDGE_SIZE, TILE_SIZE, WALL_EDGE_COLOR);
  if (TileAtCell(map, x, y - 1) != TILE_WALL)
    DrawRectangle((int)r.x, (int)r.y, TILE_SIZE, WALL_EDGE_SIZE,
                  WALL_EDGE_COLOR);
  if (TileAtCell(map, x, y + 1) != TILE_WALL)
    DrawRectangle((int)r.x, (int)r.y + TILE_SIZE - WALL_EDGE_SIZE, TILE_SIZE,
                  WALL_EDGE_SIZE, WALL_EDGE_COLOR);
}

// The door sprite is horizontal; turn it when the wall around it is vertical
static void DrawDoor(const Map *map, Texture2D texture, int x, int y) {
  bool vertical = TileAtCell(map, x, y - 1) == TILE_WALL ||
                  TileAtCell(map, x, y + 1) == TILE_WALL;
  Vector2 center = TileCenter(x, y);
  Rectangle source = {0, 0, (float)texture.width, (float)texture.height};
  Rectangle dest = {center.x, center.y, TILE_SIZE, TILE_SIZE};
  Vector2 origin = {TILE_SIZE / 2.0f, TILE_SIZE / 2.0f};
  DrawTexturePro(texture, source, dest, origin, vertical ? 90.0f : 0.0f, WHITE);
}

void DrawMap(const Map *map, MapTextures textures, Rectangle view) {
  // Only the tiles inside the camera view
  int x0 = (int)fmaxf(0, floorf(view.x / TILE_SIZE));
  int y0 = (int)fmaxf(0, floorf(view.y / TILE_SIZE));
  int x1 =
      (int)fminf(map->width - 1, floorf((view.x + view.width) / TILE_SIZE));
  int y1 =
      (int)fminf(map->height - 1, floorf((view.y + view.height) / TILE_SIZE));

  for (int y = y0; y <= y1; y++) {
    for (int x = x0; x <= x1; x++) {
      Tile tile = map->tiles[y][x];
      if (tile == TILE_WALL) {
        DrawWall(map, x, y);
        continue;
      }

      DrawTexture(FloorTexture(textures, map->floors[y][x]), x * TILE_SIZE,
                  y * TILE_SIZE, WHITE);
      if (tile == TILE_CRATE)
        DrawTexture(textures.crate, x * TILE_SIZE, y * TILE_SIZE, WHITE);
      else if (tile == TILE_DOOR)
        DrawDoor(map, textures.door, x, y);
      else if (tile == TILE_EXIT)
        DrawExit(x, y);
    }
  }
}
