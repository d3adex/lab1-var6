#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"

#define DEPTH_SCALE_MULTIPLIER 1.25
#define ACTION_STAMINA_COST 2
#define EVENT_LOG_LEN 256

#define ITEM_ID_WOOD 1
#define ITEM_ID_STONE 2

#define MONSTER_DROP_CHANCE 50
#define TROPHY_ID_MIN 3
#define TROPHY_ID_MAX 9

#define RARE_TROPHY_ID_MIN 8
#define RARE_TROPHY_ID_MAX 9

#define BASE_TREE_HP 10
#define BASE_ROCK_HP 15

#define BASE_HEAL_HP 20
#define BASE_HEAL_STAMINA 10

#define BASE_MONSTER_HP 15
#define BASE_MONSTER_ATTACK 4
#define BASE_MONSTER_DEFENSE 2
#define BASE_MONSTER_GOLD 8

#define BOSS_STAT_MULTIPLIER 3
#define BOSS_GOLD_MULTIPLIER 5

enum EntityType {
  ENT_TREE = 0,
  ENT_ROCK,
  ENT_HEAL,
  ENT_MONSTER,
  ENT_BOSS
};

typedef struct Entity {
  enum EntityType type;
  char symbol;
  int x;
  int y;
  int hp;
  int max_hp;
  int attack;
  int defense;
  int heal_hp;
  int heal_stamina;
  int drop_item_id;
  int gold_reward;
  int is_alive;
} Entity;

typedef struct AdventureLog {
  int resources_gathered;
  int monsters_defeated;
  char last_event[EVENT_LOG_LEN];
} AdventureLog;

Entity create_entity(enum EntityType type, int x, int y, int level_depth);
Entity *find_entity_at(Entity *entities, int count, int x, int y);
const char *get_entity_name(enum EntityType type);
void interact_with_entity(Player *player, Entity *ent,
                          char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN],
                          AdventureLog *log);

#endif
