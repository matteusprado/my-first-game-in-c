#include "shoot.h"

#include "raymath.h"

void ClearShoots(Shoot *shoots, int count) {
  for (int i = 0; i < count; i++)
    shoots[i] = (Shoot){0};
}

bool FireShoot(Shoot *shoots, int count, Vector2 from, Vector2 direction,
               float speed, float damage) {
  for (int i = 0; i < count; i++) {
    if (!shoots[i].active) {
      shoots[i].position = from;
      shoots[i].speed = Vector2Scale(direction, speed);
      shoots[i].damage = damage;
      shoots[i].active = true;
      return true;
    }
  }
  return false;
}

void UpdateShoots(Shoot *shoots, int count, const Map *map) {
  for (int i = 0; i < count; i++) {
    Shoot *shoot = &shoots[i];
    if (!shoot->active)
      continue;

    shoot->position = Vector2Add(shoot->position, shoot->speed);

    // Outside the map also counts as solid
    if (IsSolid(GetTileAt(map, shoot->position)))
      shoot->active = false;
  }
}

void DrawShoots(const Shoot *shoots, int count, Color color) {
  for (int i = 0; i < count; i++) {
    if (shoots[i].active)
      DrawCircleV(shoots[i].position, SHOOT_RADIUS, color);
  }
}
