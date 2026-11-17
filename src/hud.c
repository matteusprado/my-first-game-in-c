#include "hud.h"

static void DrawCenteredText(const char *text, int y, int fontSize,
                             Color color) {
  DrawText(text, SCREEN_WIDTH / 2 - MeasureText(text, fontSize) / 2, y,
           fontSize, color);
}

static void DrawGameOverScreen(const Game *game) {
  const char *title =
      game->victory ? TextFormat("YOU BEAT ALL %d LEVELS!", MAX_LEVELS)
                    : TextFormat("YOU DIED ON LEVEL %d", game->level + 1);
  DrawCenteredText(title, SCREEN_HEIGHT / 2 - 100, 40,
                   game->victory ? DARKGREEN : MAROON);
  DrawCenteredText("PRESS [ENTER] TO PLAY AGAIN", SCREEN_HEIGHT / 2 - 50, 20,
                   GRAY);
}

void DrawHud(const Game *game) {
  if (game->gameOver) {
    DrawGameOverScreen(game);
    return;
  }

  DrawText(TextFormat("TIME: %.02f", (float)game->framesCounter / TARGET_FPS),
           10, 10, 20, WHITE);

  // Player health bar
  DrawText("HP", 10, 38, 20, WHITE);
  DrawRectangle(40, 40, 150, 16, LIGHTGRAY);
  DrawRectangle(40, 40, (int)(150 * game->player.health / PLAYER_MAX_HEALTH),
                16, RED);
  DrawText(TextFormat("%d/%d", (int)game->player.health,
                      (int)PLAYER_MAX_HEALTH),
           198, 38, 20, WHITE);

  DrawText(TextFormat("LEVEL %d/%d", game->level + 1, MAX_LEVELS), 10, 64, 20,
           WHITE);
  DrawText(TextFormat("ZOMBIES LEFT: %d", EnemiesAlive(game)), 10, 88, 20,
           WHITE);

  if (game->levelBannerFrames > 0)
    DrawCenteredText(TextFormat("LEVEL %d", game->level + 1),
                     SCREEN_HEIGHT / 2 - 100, 50, Fade(DARKBLUE, 0.8f));

  if (game->paused)
    DrawCenteredText("GAME PAUSED", SCREEN_HEIGHT / 2 - 40, 40, GRAY);
}
