#include "draw.h"

#include "raymath.h"

void DrawSpriteRotated(Texture2D texture, Vector2 position, Vector2 origin,
                       float rotation, float scale, Color tint) {
  Rectangle source = {0, 0, (float)texture.width, (float)texture.height};
  Rectangle dest = {position.x, position.y, texture.width * scale,
                    texture.height * scale};
  DrawTexturePro(texture, source, dest, Vector2Scale(origin, scale), rotation,
                 tint);
}

void DrawHealthBar(Vector2 center, float width, float health, float maxHealth) {
  int x = (int)(center.x - width / 2);
  int y = (int)center.y;
  DrawRectangle(x, y, (int)width, 4, LIGHTGRAY);
  DrawRectangle(x, y, (int)(width * health / maxHealth), 4, GREEN);
}

void DrawCenteredText(const char *text, int centerX, int y, int fontSize,
                      Color color) {
  DrawText(text, centerX - MeasureText(text, fontSize) / 2, y, fontSize, color);
}
