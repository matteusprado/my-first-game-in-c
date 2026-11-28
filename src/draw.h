// Small drawing helpers shared by the player, enemies and HUD.
#ifndef DRAW_H
#define DRAW_H

#include "raylib.h"

// Draw a texture at 'position', rotated (degrees) around 'origin'.
// 'origin' is in texture pixels; it gets scaled together with the sprite.
void DrawSpriteRotated(Texture2D texture, Vector2 position, Vector2 origin,
                       float rotation, float scale, Color tint);

// Draw a thin health bar centered horizontally on 'center'.
void DrawHealthBar(Vector2 center, float width, float health, float maxHealth);

// Draw text centered horizontally on 'centerX'.
void DrawCenteredText(const char *text, int centerX, int y, int fontSize,
                      Color color);

#endif
