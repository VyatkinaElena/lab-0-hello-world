#ifndef SAVE_H
#define SAVE_H

#include "player.h"

#define SAVE_FILE_DEFAULT "save.txt"
#define SAVE_MAGIC        "FARM_SAVE_V1"

int  save_game(const char* filename, const struct Player* p, const struct GameTime* t);
struct Player* load_game(const char* filename, struct GameTime* t, int* ok);
unsigned int calc_checksum(const struct Player* p, const struct GameTime* t);
void print_stats(const struct Player* p);

#endif