#include "menu.h"

#include "config.h"
#include "draw.h"
#include "raylib.h"

static const char *MAIN_ROWS[] = {"RESUME", "OPTIONS", "QUIT"};
#define MAIN_ROW_COUNT 3

typedef enum OptionRow {
  ROW_RESOLUTION,
  ROW_DISPLAY,
  ROW_SENSITIVITY,
  ROW_APPLY,
  ROW_BACK,
  OPTION_ROW_COUNT
} OptionRow;

static int FindResolution(const Menu *menu, Resolution resolution) {
  for (int i = 0; i < menu->resolutionCount; i++) {
    if (menu->resolutions[i].width == resolution.width &&
        menu->resolutions[i].height == resolution.height)
      return i;
  }
  return -1;
}

void OpenMenu(Menu *menu, Settings current, const Resolution *resolutions,
              int resolutionCount) {
  *menu = (Menu){
      .open = true, .screen = MENU_MAIN, .saved = current, .pending = current};
  if (resolutionCount > MAX_RESOLUTIONS)
    resolutionCount = MAX_RESOLUTIONS;
  for (int i = 0; i < resolutionCount; i++)
    menu->resolutions[i] = resolutions[i];
  menu->resolutionCount = resolutionCount;
  menu->resolutionIndex = FindResolution(menu, current.resolution);
}

static void ShowScreen(Menu *menu, MenuScreen screen) {
  menu->screen = screen;
  menu->selected = 0;
}

static MenuAction UpdateMainScreen(Menu *menu, MenuInput input) {
  if (input.back)
    return MENU_RESUME;
  if (!input.confirm)
    return MENU_NONE;
  switch (menu->selected) {
  case 0:
    return MENU_RESUME;
  case 1:
    ShowScreen(menu, MENU_OPTIONS);
    return MENU_NONE;
  default:
    return MENU_QUIT;
  }
}

// Step through the offered resolutions. One not in the list (from an edited
// settings file) jumps to the first or last.
static void ChangeResolution(Menu *menu, int step) {
  if (menu->resolutionCount == 0)
    return;
  int index = menu->resolutionIndex;
  if (index < 0)
    index = step > 0 ? 0 : menu->resolutionCount - 1;
  else
    index = (index + step + menu->resolutionCount) % menu->resolutionCount;
  menu->resolutionIndex = index;
  menu->pending.resolution = menu->resolutions[index];
}

static void ChangeOption(Menu *menu, int step) {
  Settings *pending = &menu->pending;
  switch (menu->selected) {
  case ROW_RESOLUTION:
    ChangeResolution(menu, step);
    break;
  case ROW_DISPLAY:
    pending->fullscreen = !pending->fullscreen;
    break;
  case ROW_SENSITIVITY:
    pending->sensitivity =
        ClampSensitivity(pending->sensitivity + step * SENSITIVITY_STEP);
    break;
  }
}

static MenuAction UpdateOptionsScreen(Menu *menu, MenuInput input) {
  if (input.left || input.right)
    ChangeOption(menu, input.right ? 1 : -1);

  bool back = input.back || (input.confirm && menu->selected == ROW_BACK);
  if (back) { // forget what wasn't applied
    menu->pending = menu->saved;
    menu->resolutionIndex = FindResolution(menu, menu->saved.resolution);
    ShowScreen(menu, MENU_MAIN);
    menu->selected = 1; // back on OPTIONS
    return MENU_NONE;
  }
  if (input.confirm && menu->selected == ROW_APPLY) {
    menu->saved = menu->pending;
    return MENU_APPLY;
  }
  return MENU_NONE;
}

MenuAction UpdateMenu(Menu *menu, MenuInput input) {
  if (!menu->open)
    return MENU_NONE;

  int rows = menu->screen == MENU_MAIN ? MAIN_ROW_COUNT : OPTION_ROW_COUNT;
  if (input.down)
    menu->selected = (menu->selected + 1) % rows;
  if (input.up)
    menu->selected = (menu->selected + rows - 1) % rows;

  if (menu->screen == MENU_MAIN)
    return UpdateMainScreen(menu, input);
  return UpdateOptionsScreen(menu, input);
}

static Color RowColor(const Menu *menu, int row) {
  return menu->selected == row ? YELLOW : WHITE;
}

static void DrawMainScreen(const Menu *menu, int centerX) {
  DrawCenteredText("PAUSED", centerX, SCREEN_HEIGHT / 2 - 160, 50, WHITE);
  for (int i = 0; i < MAIN_ROW_COUNT; i++)
    DrawCenteredText(MAIN_ROWS[i], centerX, SCREEN_HEIGHT / 2 - 60 + i * 50,
                     30, RowColor(menu, i));
}

static void DrawOptionsScreen(const Menu *menu, int centerX) {
  const Settings *pending = &menu->pending;
  const char *rows[OPTION_ROW_COUNT] = {
      TextFormat("RESOLUTION   < %dx%d >", pending->resolution.width,
                 pending->resolution.height),
      TextFormat("DISPLAY   < %s >",
                 pending->fullscreen ? "FULLSCREEN" : "WINDOWED"),
      TextFormat("MOUSE SENSITIVITY   < %.2f >", pending->sensitivity),
      "APPLY",
      "BACK",
  };
  // TextFormat reuses a few buffers, so the rows above stay valid until
  // the next calls
  DrawCenteredText("OPTIONS", centerX, SCREEN_HEIGHT / 2 - 220, 50, WHITE);
  for (int i = 0; i < OPTION_ROW_COUNT; i++)
    DrawCenteredText(rows[i], centerX, SCREEN_HEIGHT / 2 - 120 + i * 50, 30,
                     RowColor(menu, i));
  DrawCenteredText("[UP/DOWN] CHOOSE   [LEFT/RIGHT] CHANGE   [ENTER] SELECT   "
                   "[ESC] BACK",
                   centerX, SCREEN_HEIGHT / 2 + 160, 20, GRAY);
}

void DrawMenu(const Menu *menu, float width) {
  if (!menu->open)
    return;
  DrawRectangle(0, 0, (int)width + 1, SCREEN_HEIGHT, Fade(BLACK, 0.8f));
  int centerX = (int)(width / 2);
  if (menu->screen == MENU_MAIN)
    DrawMainScreen(menu, centerX);
  else
    DrawOptionsScreen(menu, centerX);
}
