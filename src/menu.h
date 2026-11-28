// The menu Esc opens: resume, options (resolution, fullscreen, mouse
// sensitivity) or quit. Like the game, it never reads the keyboard itself.
#ifndef MENU_H
#define MENU_H

#include "settings.h"

typedef enum MenuScreen { MENU_MAIN, MENU_OPTIONS } MenuScreen;

typedef enum MenuAction {
  MENU_NONE,
  MENU_RESUME, // close the menu
  MENU_APPLY,  // use menu->pending as the new settings
  MENU_QUIT,
} MenuAction;

// What the player pressed this frame. Filled by main.c, or by hand in tests.
typedef struct MenuInput {
  bool up, down;    // move between rows
  bool left, right; // change the value of an option row
  bool confirm;     // Enter
  bool back;        // Esc
} MenuInput;

typedef struct Menu {
  bool open;
  MenuScreen screen;
  int selected;             // row on the current screen
  Settings saved;           // in use now
  Settings pending;         // what the options screen shows, until Apply
  Resolution resolutions[MAX_RESOLUTIONS]; // offered on this monitor
  int resolutionCount;
  int resolutionIndex; // of pending.resolution, -1 = not in the list
} Menu;

// Open on the main screen, with the options showing 'current'.
void OpenMenu(Menu *menu, Settings current, const Resolution *resolutions,
              int resolutionCount);

MenuAction UpdateMenu(Menu *menu, MenuInput input);

// Draws in a screen SCREEN_HEIGHT tall and 'width' wide.
void DrawMenu(const Menu *menu, float width);

#endif
