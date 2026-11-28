#include "ranking.h"

#include <stdio.h>
#include <string.h>

#include "raylib.h"

static bool IsBetter(RankingEntry a, RankingEntry b) {
  if (a.points != b.points)
    return a.points > b.points;
  return a.frames < b.frames;
}

int AddRankingEntry(Ranking *ranking, RankingEntry entry) {
  int place = 0;
  while (place < ranking->count && !IsBetter(entry, ranking->entries[place]))
    place++;
  if (place >= RANKING_SIZE)
    return -1;

  // Move the worse ones down; the last one falls off a full ranking
  int last = ranking->count < RANKING_SIZE ? ranking->count : RANKING_SIZE - 1;
  for (int i = last; i > place; i--)
    ranking->entries[i] = ranking->entries[i - 1];
  ranking->entries[place] = entry;
  if (ranking->count < RANKING_SIZE)
    ranking->count++;
  return place;
}

bool LoadRanking(Ranking *ranking, const char *path) {
  *ranking = (Ranking){0};
  if (!FileExists(path))
    return false;
  char *text = LoadFileText(path);
  if (text == NULL)
    return false;

  // One "points frames name" line per entry
  const char *line = text;
  while (*line != '\0' && ranking->count < RANKING_SIZE) {
    RankingEntry entry = {0};
    if (sscanf(line, "%d %d %12[^\r\n]", &entry.points, &entry.frames,
               entry.name) == 3)
      AddRankingEntry(ranking, entry);
    const char *next = strchr(line, '\n');
    if (next == NULL)
      break;
    line = next + 1;
  }
  UnloadFileText(text);
  return true;
}

bool SaveRanking(const Ranking *ranking, const char *path) {
  char text[RANKING_SIZE * (RANKING_NAME_LENGTH + 32)] = "";
  for (int i = 0; i < ranking->count; i++) {
    const RankingEntry *entry = &ranking->entries[i];
    char line[RANKING_NAME_LENGTH + 32];
    snprintf(line, sizeof line, "%d %d %s\n", entry->points, entry->frames,
             entry->name);
    strcat(text, line);
  }
  return SaveFileText(path, text);
}

const char *RankingPath(int level) {
  return TextFormat("ranking%d.txt", level + 1);
}
