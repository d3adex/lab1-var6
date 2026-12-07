#include "entity.h"
#include <stddef.h>

static int scale_stat(int base_value, int level_depth) {
  double scale = 1.0 + (level_depth - 1) * (DEPTH_SCALE_MULTIPLIER - 1.0);
  return (int)(base_value * scale);
}

Entity create_entity(enum EntityType type, int x, int y, int level_depth) {
  Entity ent = {0};
  ent.type = type;
  ent.x = x;
  ent.y = y;
  ent.is_alive = 1;

  switch (type) {
  case ENT_TREE:
    ent.symbol = 'T';
    ent.max_hp = scale_stat(BASE_TREE_HP, level_depth);
    ent.hp = ent.max_hp;
    ent.drop_item_id = ITEM_ID_WOOD;
    break;

  case ENT_ROCK:
    ent.symbol = 'R';
    ent.max_hp = scale_stat(BASE_ROCK_HP, level_depth);
    ent.hp = ent.max_hp;
    ent.drop_item_id = ITEM_ID_STONE;
    break;

  case ENT_HEAL:
    ent.symbol = '+';
    ent.max_hp = 1;
    ent.hp = 1;
    ent.heal_hp = BASE_HEAL_HP;
    ent.heal_stamina = BASE_HEAL_STAMINA;
    break;

  case ENT_MONSTER:
    ent.symbol = 'M';
    ent.max_hp = scale_stat(BASE_MONSTER_HP, level_depth);
    ent.hp = ent.max_hp;
    ent.attack = scale_stat(BASE_MONSTER_ATTACK, level_depth);
    ent.defense = scale_stat(BASE_MONSTER_DEFENSE, level_depth);
    ent.gold_reward = scale_stat(BASE_MONSTER_GOLD, level_depth);
    break;
  }

  return ent;
}

Entity *find_entity_at(Entity *entities, int count, int x, int y) {
  if (entities == NULL) {
    return NULL;
  }

  for (int i = 0; i < count; i++) {
    if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) {
      return &entities[i];
    }
  }
  return NULL;
}

const char *get_entity_name(enum EntityType type) {
  switch (type) {
  case ENT_TREE:
    return "Дерево";
  case ENT_ROCK:
    return "Камень";
  case ENT_HEAL:
    return "Целебный куст";
  case ENT_MONSTER:
    return "Монстр";
  default:
    return "Объект";
  }
}