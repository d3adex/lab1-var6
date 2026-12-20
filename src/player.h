#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"
#include <time.h>

#define START_HP 100
#define START_STAMINA 50
#define START_GOLD 0
#define START_ATTACK 5
#define START_DEFENSE 2
#define MAP_SELL_PRICE 25
#define NO_FLOOR_RECORD -1
#define SECONDS_IN_MINUTE 60

typedef struct Stats {
  int total_steps;
  int trees_chopped;
  int rocks_mined;
  int heals_collected;
  int monsters_defeated;
  int max_floor_reached;
  int max_damage_dealt;
  int max_damage_taken;
  int best_floor_time_sec;
  int total_play_time_sec;
} Stats;

typedef struct Player {
  char name[MAX_NAME_LEN + 1];
  int hp;
  int max_hp;
  int stamina;
  int max_stamina;
  int attack;
  int defense;
  int gold;
  int sketched_maps;
  int x;
  int y;
  int day;
  int hour;
  int inventory[MAX_ITEMS];
  int inventory_size;
  Stats stats;
  time_t session_start_time;
} Player;

// Жизненный цикл персонажа
Player *create_player(void);
void recreate_player(Player **player);
void free_player(Player *player);
int check_player_exists(const Player *player);

// Статистика
void reset_player_stats(Player *player);
int get_total_play_time(const Player *player);
void print_player_stats(const Player *player);

// Карточка, режим дня и продажа карт
void print_player_card(const Player *player,
                       char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]);
void manage_time_menu(Player *player);
void sell_sketched_maps(Player *player);

// Инвентарь
int add_item_to_inventory(Player *player, int item_id);
void check_inventory(const Player *player,
                     char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]);
void put_item_in_slot(Player *player,
                      char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]);
void drop_item(Player *player, char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]);
void check_weights(const Player *player,
                   char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]);
void find_item_by_name(const Player *player,
                       char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]);

// Файловые операции игрока
void player_save_diary(const Player *player,
                       char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]);
void player_check_recipes(const Player *player,
                          char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]);

#endif
