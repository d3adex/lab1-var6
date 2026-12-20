#ifndef SAVE_H
#define SAVE_H

#include "player.h"

#define DEFAULT_SAVE_FILE DATA_FILE("save.txt")
#define SAVE_HEADER "FARMER_SAVE"
#define SAVE_BUF_LEN 64

#define OFFLINE_GOLD_PER_MINUTE 2
#define OFFLINE_MAX_HOURS 24
#define OFFLINE_MAX_MINUTES (OFFLINE_MAX_HOURS * SECONDS_IN_MINUTE)

int save_player(const Player *player, const char *filename);
int load_player(Player **player, const char *filename);

#endif
