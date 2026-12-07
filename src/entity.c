#include "entity.h"
#include <stdio.h>
#include <stdlib.h>

static int scale_stat(int base_value, int level_depth) {
  double scale = 1.0 + (level_depth - 1) * (DEPTH_SCALE_MULTIPLIER - 1.0);
  return (int)(base_value * scale);
}

// Расчёт урона: Атака - (Защита / 2), минимум 1
static int calc_damage(int attack, int defense) {
  int dmg = attack - (defense / 2);
  return (dmg < 1) ? 1 : dmg;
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
    ent.drop_item_id =
        TROPHY_ID_MIN + rand() % (TROPHY_ID_MAX - TROPHY_ID_MIN + 1);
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

void interact_with_entity(Player *player, Entity *ent,
                          char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]) {
  switch (ent->type) {
  case ENT_TREE:
  case ENT_ROCK: {
    player->stamina -= ACTION_STAMINA_COST;
    if (player->stamina < 0) {
      player->stamina = 0;
    }

    ent->hp -= player->attack;
    if (ent->hp > 0) {
      printf("Вы ударили %s (-%d прочности). Осталось: %d/%d\n",
             get_entity_name(ent->type), player->attack, ent->hp, ent->max_hp);
    } else {
      ent->is_alive = 0;

      int slot = add_item_to_inventory(player, ent->drop_item_id);
      if (slot != -1) {
        const char *verb = (ent->type == ENT_TREE) ? "разрубили" : "разбили";
        printf("Вы %s объект и получили: %s! (слот %d)\n", verb,
               item_names[ent->drop_item_id], slot);
      } else {
        printf("Рюкзак полон! Предмет (%s) пропал.\n",
               item_names[ent->drop_item_id]);
      }
    }
    break;
  }

  case ENT_HEAL: {
    player->x = ent->x;
    player->y = ent->y;

    int old_hp = player->hp;
    int old_stamina = player->stamina;

    player->hp += ent->heal_hp;
    if (player->hp > player->max_hp) {
      player->hp = player->max_hp;
    }
    player->stamina += ent->heal_stamina;
    if (player->stamina > player->max_stamina) {
      player->stamina = player->max_stamina;
    }

    ent->is_alive = 0;

    printf("Вы собрали %s: +%d HP, +%d выносливости!\n",
           get_entity_name(ent->type), player->hp - old_hp,
           player->stamina - old_stamina);
    break;
  }

  case ENT_MONSTER: {
    player->stamina -= ACTION_STAMINA_COST;
    if (player->stamina < 0) {
      player->stamina = 0;
    }

    int dmg_to_monster = calc_damage(player->attack, ent->defense);
    ent->hp -= dmg_to_monster;

    if (ent->hp <= 0) {
      ent->is_alive = 0;
      player->gold += ent->gold_reward;
      printf("Вы нанесли %d урона и победили монстра! Награда: +%d золота.\n",
             dmg_to_monster, ent->gold_reward);

      if (rand() % 100 < MONSTER_DROP_CHANCE) {
        int slot = add_item_to_inventory(player, ent->drop_item_id);
        if (slot != -1) {
          printf("Трофей с монстра: %s! (слот %d)\n",
                 item_names[ent->drop_item_id], slot);
        } else {
          printf("Рюкзак полон! Трофей (%s) пропал.\n",
                 item_names[ent->drop_item_id]);
        }
      }
    } else {
      printf("Вы ударили монстра на %d урона (HP монстра: %d/%d, АТК: %d, "
             "ЗАЩ: %d).\n",
             dmg_to_monster, ent->hp, ent->max_hp, ent->attack, ent->defense);

      int dmg_to_player = calc_damage(ent->attack, player->defense);
      player->hp -= dmg_to_player;
      if (player->hp < 0) {
        player->hp = 0;
      }
      printf("Монстр контратаковал! Вы получили %d урона (HP: %d/%d).\n",
             dmg_to_player, player->hp, player->max_hp);
    }
    break;
  }
  }
}