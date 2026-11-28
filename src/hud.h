// Text and bars drawn on top of the game: time, health, level, points,
// messages, the end-of-level ranking and the shop between levels.
#ifndef HUD_H
#define HUD_H

#include "game.h"

// Draws in a screen SCREEN_HEIGHT tall and 'width' wide.
void DrawHud(const Game *game, float width);

#endif
