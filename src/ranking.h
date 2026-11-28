// The best runs on each map: name, time and points, saved next to the
// executable in ranking1.txt, ranking2.txt, ...
#ifndef RANKING_H
#define RANKING_H

#include <stdbool.h>

#define RANKING_SIZE 10
#define RANKING_NAME_LENGTH 12

typedef struct RankingEntry {
  char name[RANKING_NAME_LENGTH + 1];
  int points; // earned on that map
  int frames; // time it took to reach the exit
} RankingEntry;

typedef struct Ranking {
  int count;
  RankingEntry entries[RANKING_SIZE]; // best first
} Ranking;

// Insert keeping the order: more points first, then the faster time.
// Returns its place (0-based), or -1 if it didn't make the top RANKING_SIZE.
int AddRankingEntry(Ranking *ranking, RankingEntry entry);

// A missing file gives an empty ranking (and returns false).
bool LoadRanking(Ranking *ranking, const char *path);

bool SaveRanking(const Ranking *ranking, const char *path);

// File name for a level (0-based).
const char *RankingPath(int level);

#endif
