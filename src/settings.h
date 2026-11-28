// Options the player picks in the menu: resolution, fullscreen and mouse
// sensitivity, saved next to the executable in settings.txt.
#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>

#define SETTINGS_PATH "settings.txt"
#define MAX_RESOLUTIONS 16

typedef struct Resolution {
  int width, height;
} Resolution;

typedef struct Settings {
  Resolution resolution; // size the game is drawn at
  bool fullscreen;       // borderless, covering the monitor
  float sensitivity;     // crosshair speed, 1 = same as the mouse
} Settings;

// Fullscreen at the monitor's size, normal sensitivity.
Settings DefaultSettings(int monitorWidth, int monitorHeight);

// Values missing or broken in the file keep what *settings already has.
// A missing file returns false.
bool LoadSettings(Settings *settings, const char *path);

bool SaveSettings(const Settings *settings, const char *path);

float ClampSensitivity(float sensitivity);

// Common resolutions that fit the monitor, plus the monitor's own, smallest
// first. Returns how many were written to 'out'.
int AvailableResolutions(int monitorWidth, int monitorHeight,
                         Resolution out[MAX_RESOLUTIONS]);

#endif
