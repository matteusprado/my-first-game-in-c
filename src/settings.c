#include "settings.h"

#include <stdio.h>
#include <string.h>

#include "config.h"
#include "raylib.h"

static const Resolution COMMON_RESOLUTIONS[] = {
    {1280, 720},  {1366, 768},  {1440, 900},  {1600, 900},  {1680, 1050},
    {1920, 1080}, {1920, 1200}, {2560, 1440}, {2560, 1600}, {3840, 2160},
};
#define COMMON_COUNT                                                           \
  (int)(sizeof COMMON_RESOLUTIONS / sizeof COMMON_RESOLUTIONS[0])

Settings DefaultSettings(int monitorWidth, int monitorHeight) {
  return (Settings){.resolution = {monitorWidth, monitorHeight},
                    .fullscreen = true,
                    .sensitivity = 1.0f};
}

float ClampSensitivity(float sensitivity) {
  if (!(sensitivity >= SENSITIVITY_MIN)) // also catches NaN
    return SENSITIVITY_MIN;
  if (sensitivity > SENSITIVITY_MAX)
    return SENSITIVITY_MAX;
  return sensitivity;
}

bool LoadSettings(Settings *settings, const char *path) {
  if (!FileExists(path))
    return false;
  char *text = LoadFileText(path);
  if (text == NULL)
    return false;

  // One "key value" line per setting
  const char *line = text;
  while (*line != '\0') {
    int number;
    float decimal;
    if (sscanf(line, "width %d", &number) == 1 && number > 0)
      settings->resolution.width = number;
    else if (sscanf(line, "height %d", &number) == 1 && number > 0)
      settings->resolution.height = number;
    else if (sscanf(line, "fullscreen %d", &number) == 1)
      settings->fullscreen = number != 0;
    else if (sscanf(line, "sensitivity %f", &decimal) == 1)
      settings->sensitivity = ClampSensitivity(decimal);
    const char *next = strchr(line, '\n');
    if (next == NULL)
      break;
    line = next + 1;
  }
  UnloadFileText(text);
  return true;
}

bool SaveSettings(const Settings *settings, const char *path) {
  char text[128];
  snprintf(text, sizeof text,
           "width %d\nheight %d\nfullscreen %d\nsensitivity %.2f\n",
           settings->resolution.width, settings->resolution.height,
           settings->fullscreen, settings->sensitivity);
  return SaveFileText(path, text);
}

static bool IsSmaller(Resolution a, Resolution b) {
  if (a.width != b.width)
    return a.width < b.width;
  return a.height < b.height;
}

int AvailableResolutions(int monitorWidth, int monitorHeight,
                         Resolution out[MAX_RESOLUTIONS]) {
  Resolution native = {monitorWidth, monitorHeight};
  int count = 0;
  bool nativeAdded = false;
  for (int i = 0; i < COMMON_COUNT && count < MAX_RESOLUTIONS - 1; i++) {
    Resolution r = COMMON_RESOLUTIONS[i];
    if (r.width > monitorWidth || r.height > monitorHeight)
      continue;
    // The monitor's own size goes in its place in the order
    if (!nativeAdded && IsSmaller(native, r)) {
      out[count++] = native;
      nativeAdded = true;
    }
    if (r.width == native.width && r.height == native.height)
      nativeAdded = true;
    out[count++] = r;
  }
  if (!nativeAdded)
    out[count++] = native;
  return count;
}
