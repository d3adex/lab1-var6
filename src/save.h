#ifndef SAVE_H
#define SAVE_H

#include "player.h"

#define DEFAULT_SAVE_FILE DATA_FILE("save.txt")
#define SAVE_HEADER "FARMER_SAVE"
#define SAVE_BUF_LEN 64

int save_player(const Player *player, const char *filename);
int load_player(Player **player, const char *filename);

#endif
