#include "hud.h"

#include "draw.h"

// Center of the screen DrawHud is drawing on
static int centerX;

static void DrawCentered(const char *text, int y, int fontSize, Color color) {
  DrawCenteredText(text, centerX, y, fontSize, color);
}

// mm:ss.cc
static const char *FormatTime(int frames) {
  int hundredths = frames * 100 / TARGET_FPS;
  return TextFormat("%02d:%02d.%02d", hundredths / 6000, hundredths / 100 % 60,
                    hundredths % 100);
}

static void DrawGameOverScreen(const Game *game) {
  const char *title =
      game->victory ? TextFormat("YOU BEAT ALL %d LEVELS!", MAX_LEVELS)
                    : TextFormat("YOU DIED ON LEVEL %d", game->level + 1);
  DrawCentered(title, SCREEN_HEIGHT / 2 - 100, 40,
                   game->victory ? DARKGREEN : MAROON);
  DrawCentered("PRESS [ENTER] TO PLAY AGAIN", SCREEN_HEIGHT / 2 - 50, 20,
                   GRAY);
}

// Time, points and bonuses earned on the level that just ended
static void DrawLevelSummary(const Game *game) {
  int kills = game->levelPoints;
  if (game->clearBonus)
    kills -= CLEAR_BONUS;
  if (game->flawlessBonus)
    kills -= FLAWLESS_BONUS;

  DrawCentered(TextFormat("TIME %s   KILLS %d", FormatTime(game->levelFrames),
                              kills),
                   80, 20, WHITE);
  if (game->flawlessBonus)
    DrawCentered(TextFormat("ALL ZOMBIES KILLED +%d   FLAWLESS +%d",
                                CLEAR_BONUS, FLAWLESS_BONUS),
                     106, 20, YELLOW);
  else if (game->clearBonus)
    DrawCentered(TextFormat("ALL ZOMBIES KILLED +%d", CLEAR_BONUS), 106,
                     20, YELLOW);
  else
    DrawCentered("NO BONUS: SOME ZOMBIES ARE STILL ALIVE", 106, 20, GRAY);
  DrawCentered(TextFormat("LEVEL POINTS: %d", game->levelPoints), 132, 20,
                   WHITE);
}

static void DrawNameEntry(const Game *game) {
  DrawCentered("TYPE YOUR NAME", 190, 20, GRAY);
  // Blinking cursor, twice a second
  bool cursor = (int)(GetTime() * 2) % 2 == 0;
  DrawCentered(TextFormat("%s%s", game->playerName, cursor ? "_" : " "),
                   220, 40, WHITE);
  DrawCentered("[ENTER] SAVE", 290, 20, GRAY);
}

// Top runs on this map, with this run in yellow
static void DrawRankingTable(const Game *game) {
  const int left = centerX - 200;
  DrawText("#   NAME            TIME       POINTS", left, 165, 20, GRAY);
  for (int i = 0; i < game->ranking.count; i++) {
    const RankingEntry *entry = &game->ranking.entries[i];
    Color color = (i == game->rankingPlace) ? YELLOW : WHITE;
    int y = 188 + i * 20;
    DrawText(TextFormat("%d", i + 1), left, y, 20, color);
    DrawText(entry->name, left + 40, y, 20, color);
    DrawText(FormatTime(entry->frames), left + 200, y, 20, color);
    DrawText(TextFormat("%d", entry->points), left + 320, y, 20, color);
  }
  if (game->rankingPlace < 0)
    DrawCentered("NOT IN THE TOP 10 THIS TIME", 392, 20, GRAY);
  DrawCentered("[ENTER] CONTINUE", 420, 20, GRAY);
}

// Shown after reaching the exit: summary, then name entry or the ranking.
static void DrawLevelCompleteScreen(const Game *game) {
  DrawRectangle(0, 0, 2 * centerX + 1, SCREEN_HEIGHT, Fade(BLACK, 0.85f));
  DrawCentered(TextFormat("LEVEL %d ESCAPED", game->level + 1), 30, 40,
                   DARKGREEN);
  DrawLevelSummary(game);
  if (game->nameSubmitted)
    DrawRankingTable(game);
  else
    DrawNameEntry(game);
}

// Shown between levels: the guns for sale and how to continue.
static void DrawShopScreen(const Game *game) {
  DrawRectangle(0, 0, 2 * centerX + 1, SCREEN_HEIGHT, Fade(BLACK, 0.7f));
  DrawCentered(TextFormat("LEVEL %d ESCAPED", game->level + 1),
                   SCREEN_HEIGHT / 2 - 200, 40, DARKGREEN);
  DrawCentered(TextFormat("POINTS: %d", game->points),
                   SCREEN_HEIGHT / 2 - 140, 30, WHITE);

  for (int i = 0; i < WEAPON_COUNT; i++) {
    const Weapon *weapon = &WEAPONS[i];
    Color color = GRAY; // too expensive
    if (game->weapon == (WeaponId)i)
      color = GREEN;
    else if (game->owned[i])
      color = WHITE;
    else if (game->points >= weapon->price)
      color = YELLOW;
    DrawCentered(
        TextFormat("[%d] %s  %d", i + 1, weapon->name, weapon->price),
        SCREEN_HEIGHT / 2 - 70 + i * 40, 30, color);
  }

  DrawCentered("[1-3] BUY / EQUIP   [ENTER] NEXT LEVEL",
                   SCREEN_HEIGHT / 2 + 80, 20, GRAY);
}

void DrawHud(const Game *game, float width) {
  centerX = (int)(width / 2);
  if (game->gameOver) {
    DrawGameOverScreen(game);
    return;
  }

  DrawText(TextFormat("TIME: %s", FormatTime(game->levelFrames)), 10, 10, 20,
           WHITE);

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
  DrawText(TextFormat("POINTS: %d", game->points), 10, 112, 20, WHITE);
  DrawText(TextFormat("GUN: %s", WEAPONS[game->weapon].name), 10, 136, 20,
           WHITE);

  if (game->levelComplete) {
    DrawLevelCompleteScreen(game);
    return;
  }
  if (game->levelCleared) {
    DrawShopScreen(game);
    return;
  }

  if (game->levelBannerFrames > 0) {
    DrawCentered(TextFormat("LEVEL %d", game->level + 1),
                     SCREEN_HEIGHT / 2 - 100, 50, Fade(DARKBLUE, 0.8f));
    DrawCentered("FIND THE EXIT", SCREEN_HEIGHT / 2 - 40, 30,
                     Fade(DARKBLUE, 0.8f));
  }

  if (game->paused)
    DrawCentered("GAME PAUSED", SCREEN_HEIGHT / 2 - 40, 40, GRAY);
}
