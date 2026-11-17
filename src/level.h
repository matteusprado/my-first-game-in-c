// Which map each level uses and how fast its zombies are.
#ifndef LEVEL_H
#define LEVEL_H

#include "config.h"

typedef struct Level {
  const char *mapFile; // relative to the executable
  float speedMultiplier;
} Level;

extern const Level LEVELS[MAX_LEVELS];

#endif
