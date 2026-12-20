#include "entity.h"
#include <stdio.h>
#include <stdlib.h>

static int scale_stat(int base_value, int level_depth) {
  double scale = 1.0 + (level_depth - 1) * (DEPTH_SCALE_MULTIPLIER - 1.0);
  return (int)(base_value * scale);
}

// Расчёт урона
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

  case ENT_BOSS:
    ent.symbol = 'B';
    ent.max_hp =
        scale_stat(BASE_MONSTER_HP, level_depth) * BOSS_STAT_MULTIPLIER;
    ent.hp = ent.max_hp;
    ent.attack =
        scale_stat(BASE_MONSTER_ATTACK, level_depth) * BOSS_STAT_MULTIPLIER;
    ent.defense =
        scale_stat(BASE_MONSTER_DEFENSE, level_depth) * BOSS_STAT_MULTIPLIER;
    ent.gold_reward =
        scale_stat(BASE_MONSTER_GOLD, level_depth) * BOSS_GOLD_MULTIPLIER;
    ent.drop_item_id = RARE_TROPHY_ID_MIN +
                       rand() % (RARE_TROPHY_ID_MAX - RARE_TROPHY_ID_MIN + 1);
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
  case ENT_BOSS:
    return "Босс-Хранитель";
  default:
    return "Объект";
  }
}

void interact_with_entity(Player *player, Entity *ent,
                          char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN],
                          AdventureLog *log) {
  switch (ent->type) {
  case ENT_TREE:
  case ENT_ROCK: {
    player->stamina -= ACTION_STAMINA_COST;
    if (player->stamina < 0) {
      player->stamina = 0;
    }

    ent->hp -= player->attack;
    if (ent->hp > 0) {
      snprintf(log->last_event, sizeof(log->last_event),
               "Вы ударили %s (-%d прочности, осталось %d/%d).",
               get_entity_name(ent->type), player->attack, ent->hp,
               ent->max_hp);
    } else {
      ent->is_alive = 0;

      int slot = add_item_to_inventory(player, ent->drop_item_id);
      if (slot != -1) {
        log->resources_gathered++;
        if (ent->type == ENT_TREE) {
          player->stats.trees_chopped++;
        } else {
          player->stats.rocks_mined++;
        }
        const char *verb = (ent->type == ENT_TREE) ? "разрубили" : "разбили";
        snprintf(log->last_event, sizeof(log->last_event),
                 "Вы %s объект и получили: %s! (слот %d)", verb,
                 item_names[ent->drop_item_id], slot);
      } else {
        snprintf(log->last_event, sizeof(log->last_event),
                 "Рюкзак полон! Предмет (%s) пропал.",
                 item_names[ent->drop_item_id]);
      }
    }
    break;
  }

  case ENT_HEAL: {
    player->x = ent->x;
    player->y = ent->y;
    player->stats.total_steps++;
    player->stats.heals_collected++;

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

    snprintf(log->last_event, sizeof(log->last_event),
             "Вы собрали %s: +%d HP, +%d выносливости.",
             get_entity_name(ent->type), player->hp - old_hp,
             player->stamina - old_stamina);
    break;
  }

  case ENT_MONSTER:
  case ENT_BOSS: {
    player->stamina -= ACTION_STAMINA_COST;
    if (player->stamina < 0) {
      player->stamina = 0;
    }

    int dmg_to_monster = calc_damage(player->attack, ent->defense);
    if (dmg_to_monster > player->stats.max_damage_dealt) {
      player->stats.max_damage_dealt = dmg_to_monster;
    }
    ent->hp -= dmg_to_monster;

    if (ent->hp <= 0) {
      ent->is_alive = 0;
      log->monsters_defeated++;
      player->stats.monsters_defeated++;
      player->gold += ent->gold_reward;

      int is_boss = (ent->type == ENT_BOSS);
      int got_drop = is_boss || (rand() % 100 < MONSTER_DROP_CHANCE);

      if (got_drop) {
        int slot = add_item_to_inventory(player, ent->drop_item_id);
        const char *trophy_label = is_boss ? "редкий трофей" : "трофей";
        if (slot != -1) {
          snprintf(log->last_event, sizeof(log->last_event),
                   "%s повержен (-%d HP)! +%d зол., %s: %s (слот %d).",
                   get_entity_name(ent->type), dmg_to_monster, ent->gold_reward,
                   trophy_label, item_names[ent->drop_item_id], slot);
        } else {
          snprintf(
              log->last_event, sizeof(log->last_event),
              "%s повержен (-%d HP)! +%d зол. Рюкзак полон, %s (%s) пропал.",
              get_entity_name(ent->type), dmg_to_monster, ent->gold_reward,
              trophy_label, item_names[ent->drop_item_id]);
        }
      } else {
        snprintf(log->last_event, sizeof(log->last_event),
                 "%s повержен (-%d HP)! Награда: +%d золота.",
                 get_entity_name(ent->type), dmg_to_monster, ent->gold_reward);
      }
    } else {
      int dmg_to_player = calc_damage(ent->attack, player->defense);
      if (dmg_to_player > player->stats.max_damage_taken) {
        player->stats.max_damage_taken = dmg_to_player;
      }
      player->hp -= dmg_to_player;
      if (player->hp < 0) {
        player->hp = 0;
      }
      snprintf(log->last_event, sizeof(log->last_event),
               "Вы нанесли %d урона (%s: %d/%d HP). Контратака: -%d HP.",
               dmg_to_monster, get_entity_name(ent->type), ent->hp, ent->max_hp,
               dmg_to_player);
    }
    break;
  }
  }
}
