#include "map.h"
#include "utils.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Название биома для вывода на экран
static const char *get_biome_name(enum Biome biome) {
  switch (biome) {
  case BIOME_LIGHT_FOREST:
    return "Редколесье";
  case BIOME_SWAMP:
    return "Топь";
  case BIOME_STONE_RUINS:
    return "Каменные руины";
  case BIOME_CRYSTAL_CAVE:
    return "Кристальная пещера";
  default:
    return "Неизвестно";
  }
}

// Случайный выбор биома и его параметров
static MapInfo generate_map_info(void) {
  MapInfo info;
  info.biome = (enum Biome)(rand() % BIOME_COUNT);
  info.is_mapped = 0;

  switch (info.biome) {
  case BIOME_LIGHT_FOREST:
    info.obstacle_chance = 15;
    info.gold_multiplier = 1;
    info.step_stamina_cost = 1;
    break;
  case BIOME_SWAMP:
    info.obstacle_chance = 20;
    info.gold_multiplier = 1;
    info.step_stamina_cost = 2;
    break;
  case BIOME_STONE_RUINS:
    info.obstacle_chance = 35;
    info.gold_multiplier = 2;
    info.step_stamina_cost = 1;
    break;
  case BIOME_CRYSTAL_CAVE:
    info.obstacle_chance = 25;
    info.gold_multiplier = 3;
    info.step_stamina_cost = 1;
    break;
  default:
    info.obstacle_chance = 20;
    info.gold_multiplier = 1;
    info.step_stamina_cost = 1;
    break;
  }

  return info;
}

// Поиск случайной свободной клетки '.'
static int random_free_cell(const Map *map, int *cell_x, int *cell_y) {
  int free_cells = 0;
  for (int y = 0; y < map->height; y++) {
    for (int x = 0; x < map->width; x++) {
      if (map->grid[y][x] == CELL_EMPTY) {
        free_cells++;
      }
    }
  }
  if (free_cells == 0) {
    return 0;
  }

  int target = rand() % free_cells;
  for (int y = 0; y < map->height; y++) {
    for (int x = 0; x < map->width; x++) {
      if (map->grid[y][x] == CELL_EMPTY) {
        if (target == 0) {
          *cell_x = x;
          *cell_y = y;
          return 1;
        }
        target--;
      }
    }
  }
  return 0;
}

// Установка решётки (X) по всему периметру карты
static void place_gate_border(Map *map) {
  for (int x = 0; x < map->width; x++) {
    map->grid[0][x] = CELL_GATE;
    map->grid[map->height - 1][x] = CELL_GATE;
  }
  for (int y = 0; y < map->height; y++) {
    map->grid[y][0] = CELL_GATE;
    map->grid[y][map->width - 1] = CELL_GATE;
  }
  map->is_locked = 1;
}

// Снятие решётки (X) по всему периметру карты после победы над Боссом
static void remove_gate_border(Map *map, AdventureLog *log) {
  for (int x = 0; x < map->width; x++) {
    if (map->grid[0][x] == CELL_GATE) {
      map->grid[0][x] = CELL_EMPTY;
    }
    if (map->grid[map->height - 1][x] == CELL_GATE) {
      map->grid[map->height - 1][x] = CELL_EMPTY;
    }
  }
  for (int y = 0; y < map->height; y++) {
    if (map->grid[y][0] == CELL_GATE) {
      map->grid[y][0] = CELL_EMPTY;
    }
    if (map->grid[y][map->width - 1] == CELL_GATE) {
      map->grid[y][map->width - 1] = CELL_EMPTY;
    }
  }
  map->is_locked = 0;

  size_t len = strlen(log->last_event);
  if (len < sizeof(log->last_event) - 1) {
    snprintf(log->last_event + len, sizeof(log->last_event) - len,
             " Решётка (X) снята, путь открыт!");
  }
}

// Случайный выбор типа сущности (35% дерево, 35% камень, 12% лечение, 18% монстр)
static enum EntityType pick_entity_type(void) {
  int roll = rand() % 100;
  if (roll < 35) {
    return ENT_TREE;
  }
  if (roll < 70) {
    return ENT_ROCK;
  }
  if (roll < 82) {
    return ENT_HEAL;
  }
  return ENT_MONSTER;
}

// Динамическое создание карты, её сетки и массива сущностей
Map *create_map(int level_depth) {
  Map *map = malloc(sizeof(Map));
  if (map == NULL) {
    return NULL;
  }

  map->width = rand() % MAP_SIZE_RANGE + MAP_MIN_SIZE;
  map->height = rand() % MAP_SIZE_RANGE + MAP_MIN_SIZE;
  map->level_depth = level_depth;
  map->info = generate_map_info();
  map->grid = NULL;
  map->entities = NULL;
  map->entity_count = 0;
  map->is_locked = 0;

  map->grid = malloc(map->height * sizeof(char *));
  if (map->grid == NULL) {
    free_map(map);
    return NULL;
  }

  for (int y = 0; y < map->height; y++) {
    map->grid[y] = malloc(map->width + 1);
    if (map->grid[y] == NULL) {
      map->height = y;
      free_map(map);
      return NULL;
    }
    for (int x = 0; x < map->width; x++) {
      map->grid[y][x] = CELL_EMPTY;
    }
    map->grid[y][map->width] = '\0';
  }

  int has_boss = (level_depth > 0 && level_depth % BOSS_FLOOR_INTERVAL == 0);
  if (has_boss) {
    place_gate_border(map);
  }

  // Размещаем лагерь (внутри периметра, если есть решётка)
  random_free_cell(map, &map->camp_x, &map->camp_y);
  map->grid[map->camp_y][map->camp_x] = CELL_CAMP;

  // Количество сущностей в процентах от доступной площади карты
  int area = has_boss ? (map->width - 2) * (map->height - 2)
                      : map->width * map->height;
  int max_entities = area - 2;
  int regular_count = (area * map->info.obstacle_chance) / 100;
  if (regular_count < 1 && max_entities >= 1) {
    regular_count = 1;
  }
  if (regular_count + has_boss > max_entities) {
    regular_count = max_entities - has_boss;
    if (regular_count < 0) {
      regular_count = 0;
    }
  }

  int total_entities = regular_count + has_boss;
  if (total_entities > 0) {
    map->entities = malloc(total_entities * sizeof(Entity));
    if (map->entities == NULL) {
      free_map(map);
      return NULL;
    }

    if (has_boss) {
      int bx = 0, by = 0;
      if (random_free_cell(map, &bx, &by)) {
        map->entities[map->entity_count] =
            create_entity(ENT_BOSS, bx, by, level_depth);
        map->grid[by][bx] = map->entities[map->entity_count].symbol;
        map->entity_count++;
      } else {
        map->is_locked = 0;
      }
    }

    for (int i = 0; i < regular_count; i++) {
      int ex = 0, ey = 0;
      if (!random_free_cell(map, &ex, &ey)) {
        break;
      }
      enum EntityType type = pick_entity_type();
      map->entities[map->entity_count] =
          create_entity(type, ex, ey, level_depth);
      map->grid[ey][ex] = map->entities[map->entity_count].symbol;
      map->entity_count++;
    }
  }

  map->scream_x = -1;
  map->scream_y = -1;
  map->scream_radius = 0;
  map->scream_steps = 0;

  return map;
}

// Освобождение памяти карты и массива сущностей
void free_map(Map *map) {
  if (map == NULL) {
    return;
  }

  if (map->entities != NULL) {
    free(map->entities);
  }

  if (map->grid != NULL) {
    for (int y = 0; y < map->height; y++) {
      free(map->grid[y]);
    }
    free(map->grid);
  }

  uintptr_t addr = (uintptr_t)map;
  free(map);
  printf("Память структуры по адресу %p освобождена\n", (void *)addr);
}

// Вывод HUD и последнего события под картой
static void print_hud(const Map *map, const Player *player,
                      const AdventureLog *log) {
  printf("HP: %d/%d | Вын: %d/%d | АТК/ЗАЩ: %d/%d | Золото: %d | "
         "Этаж: %d (%s) | %02d:00\n",
         player->hp, player->max_hp, player->stamina, player->max_stamina,
         player->attack, player->defense, player->gold, map->level_depth,
         get_biome_name(map->info.biome), player->hour);
  printf("Последнее событие: %s\n", log->last_event);
}

// Отрисовка карты с туманом
void print_map(const Map *map, const Player *player) {
  putchar('\n');
  for (int y = 0; y < map->height; y++) {
    for (int x = 0; x < map->width; x++) {
      int dx = x - map->scream_x;
      int dy = y - map->scream_y;

      if (x == player->x && y == player->y) {
        putchar(CELL_HERO);
      } else if (map->grid[y][x] == CELL_GATE) {
        putchar(CELL_GATE);
      } else if (map->scream_steps > 0 &&
                 dx * dx + dy * dy <= map->scream_radius * map->scream_radius) {
        putchar(map->grid[y][x]);
      } else {
        putchar(CELL_FOG);
      }
    }
    putchar('\n');
  }
}

// Проверка допуска к походу
static int can_start_adventure(const Player *player) {
  if (!check_player_exists(player)) {
    return 0;
  }
  if (player->hp <= 0) {
    printf("Здоровье на нуле! Сначала выспитесь.\n");
    return 0;
  }
  if (player->stamina <= 0) {
    printf("Выносливость равна 0! Сначала отдохните.\n");
    return 0;
  }
  if (player->hour == NIGHT_HOUR) {
    printf("На часах %02d:00 ночи! Слишком опасно идти в лес, пора спать.\n",
           NIGHT_HOUR);
    return 0;
  }
  return 1;
}

// Обработка обморока / поражения и экстренной эвакуации
static void handle_faint(Map *map, Player *player, const AdventureLog *log) {
  int lost_gold = player->gold - (player->gold / 2);
  player->gold /= 2;

  printf("\nПоследнее событие: %s\n", log->last_event);

  if (player->hp <= 0) {
    printf("Вы потеряли сознание от ран! Спасательная служба доставила вас "
           "домой.\n");
  } else if (player->hour == NIGHT_HOUR) {
    printf("Наступило %02d:00 ночи! Спасательная служба доставила вас домой.\n",
           NIGHT_HOUR);
  } else {
    printf("Вы упали без сил! Спасательная служба доставила вас домой.\n");
  }
  printf(
      "За услуги спасения забрали половину золота (-%d зол.). Осталось: %d\n",
      lost_gold, player->gold);

  // Запись отчёта о походе до перевода даты на следующее утро
  save_adventure_report(player->name, player->day, map->level_depth,
                        log->resources_gathered, log->monsters_defeated,
                        "Экстренная эвакуация (Обморок)");

  // Пробуждение дома на следующее утро
  if (player->hour >= START_HOUR) {
    player->day += 1;
  }
  player->hour = START_HOUR;
  player->hp = player->max_hp;
  player->stamina = player->max_stamina;

  printf("Вы проснулись дома на следующее утро (День %d, %02d:00). "
         "Здоровье и выносливость восстановлены!\n",
         player->day, player->hour);

  free_map(map);
}

// Активация крика
static void activate_scream(Map *map, const Player *player, AdventureLog *log) {
  map->scream_x = player->x;
  map->scream_y = player->y;
  map->scream_radius = rand() % 3 + 5;
  map->scream_steps = rand() % 2 + 2;

  snprintf(log->last_event, sizeof(log->last_event),
           "Вы осмотрелись вокруг (радиус %d, на %d ход.).", map->scream_radius,
           map->scream_steps);
}

// Зарисовка текущего этажа
static void sketch_current_floor(Map *map, Player *player, AdventureLog *log) {
  if (map->info.is_mapped) {
    snprintf(log->last_event, sizeof(log->last_event),
             "Этот этаж уже зарисован!");
    return;
  }

  if (player->stamina < MAP_SKETCH_STAMINA_COST) {
    snprintf(log->last_event, sizeof(log->last_event),
             "Недостаточно выносливости для зарисовки карты (нужно %d ед.)!",
             MAP_SKETCH_STAMINA_COST);
    return;
  }

  player->stamina -= MAP_SKETCH_STAMINA_COST;
  map->info.is_mapped = 1;
  player->sketched_maps++;

  snprintf(log->last_event, sizeof(log->last_event),
           "Вы зарисовали этаж (%s)! Карт с собой: %d.",
           get_biome_name(map->info.biome), player->sketched_maps);
}

// Переход на новый этаж / участок карты
static int switch_to_new_floor(Map **map_ptr, Player *player, int next_x,
                               int next_y, AdventureLog *log,
                               time_t *floor_start_time) {
  Map *old_map = *map_ptr;
  int old_w = old_map->width;
  int old_h = old_map->height;
  int prev_depth = old_map->level_depth;
  int next_depth = prev_depth + 1;

  // Замер реального времени прохождения этажа
  time_t now = time(NULL);
  int floor_sec = (int)difftime(now, *floor_start_time);
  if (floor_sec < 0) {
    floor_sec = 0;
  }
  if (player->stats.best_floor_time_sec == NO_FLOOR_RECORD ||
      floor_sec < player->stats.best_floor_time_sec) {
    player->stats.best_floor_time_sec = floor_sec;
  }
  *floor_start_time = now;

  free_map(old_map);

  Map *new_map = create_map(next_depth);
  if (new_map == NULL) {
    *map_ptr = NULL;
    return 0;
  }

  if (next_x < 0) {
    player->x = new_map->width - 1;
    player->y = (player->y < new_map->height) ? player->y : new_map->height / 2;
  } else if (next_x >= old_w) {
    player->x = 0;
    player->y = (player->y < new_map->height) ? player->y : new_map->height / 2;
  } else if (next_y < 0) {
    player->y = new_map->height - 1;
    player->x = (player->x < new_map->width) ? player->x : new_map->width / 2;
  } else if (next_y >= old_h) {
    player->y = 0;
    player->x = (player->x < new_map->width) ? player->x : new_map->width / 2;
  }

  // На этаже с решёткой сдвигаем героя на 1 клетку внутрь от периметра
  if (new_map->is_locked) {
    if (player->x <= 0) {
      player->x = 1;
    } else if (player->x >= new_map->width - 1) {
      player->x = new_map->width - 2;
    }

    if (player->y <= 0) {
      player->y = 1;
    } else if (player->y >= new_map->height - 1) {
      player->y = new_map->height - 2;
    }
  }

  // Освобождаем точку появления героя, если на ней сгенерировалась сущность
  if (new_map->grid[player->y][player->x] != CELL_CAMP) {
    Entity *blocker = find_entity_at(new_map->entities, new_map->entity_count,
                                     player->x, player->y);
    if (blocker != NULL) {
      if (blocker->type == ENT_BOSS) {
        int new_bx = 0, new_by = 0;
        if (random_free_cell(new_map, &new_bx, &new_by)) {
          blocker->x = new_bx;
          blocker->y = new_by;
          new_map->grid[new_by][new_bx] = blocker->symbol;
        }
      } else {
        blocker->is_alive = 0;
      }
    }
    new_map->grid[player->y][player->x] = CELL_EMPTY;
  }

  player->stats.total_steps++;
  if (new_map->level_depth > player->stats.max_floor_reached) {
    player->stats.max_floor_reached = new_map->level_depth;
  }

  // Трата сил, времени и награда с учётом множителя биома
  player->stamina -= FLOOR_STAMINA_COST;
  if (player->stamina < 0) {
    player->stamina = 0;
  }
  advance_time(&player->day, &player->hour, FLOOR_TIME_COST);

  int reward = BASE_GOLD_MULTIPLIER * new_map->level_depth *
               new_map->info.gold_multiplier;
  player->gold += reward;

  if (new_map->is_locked) {
    snprintf(log->last_event, sizeof(log->last_event),
             "Этаж %d пройден за %d сек.! Этаж %d (%s, +%d зол.) заперт "
             "решёткой (X) — победите Босса (B)!",
             prev_depth, floor_sec, new_map->level_depth,
             get_biome_name(new_map->info.biome), reward);
  } else {
    snprintf(log->last_event, sizeof(log->last_event),
             "Этаж %d пройден за %d сек.! Переход на этаж %d (%s, шаг: %d "
             "вын., золото: x%d). Награда: +%d золота.",
             prev_depth, floor_sec, new_map->level_depth,
             get_biome_name(new_map->info.biome),
             new_map->info.step_stamina_cost, new_map->info.gold_multiplier,
             reward);
  }

  *map_ptr = new_map;
  return 1;
}

// Шаг героя по карте
static int move_hero(Map **map_ptr, Player *player, int dx, int dy,
                     char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN],
                     AdventureLog *log, time_t *floor_start_time) {
  Map *map = *map_ptr;
  int next_x = player->x + dx;
  int next_y = player->y + dy;

  if (next_x < 0 || next_x >= map->width || next_y < 0 ||
      next_y >= map->height) {
    if (map->is_locked) {
      snprintf(log->last_event, sizeof(log->last_event),
               "Выход с этажа заблокирован решёткой (X)! Победите Босса (B).");
      return 1;
    }
    return switch_to_new_floor(map_ptr, player, next_x, next_y, log,
                               floor_start_time);
  }

  if (map->grid[next_y][next_x] == CELL_GATE) {
    snprintf(log->last_event, sizeof(log->last_event),
             "Путь заблокирован решёткой (X)! Победите Босса (B).");
    return 1;
  }

  Entity *target =
      find_entity_at(map->entities, map->entity_count, next_x, next_y);
  if (target != NULL) {
    int was_boss = (target->type == ENT_BOSS);
    interact_with_entity(player, target, item_names, log);
    if (!target->is_alive) {
      map->grid[next_y][next_x] = CELL_EMPTY;
      if (was_boss && map->is_locked) {
        remove_gate_border(map, log);
      }
    }
    if (map->scream_steps > 0) {
      map->scream_steps--;
    }
    return 1;
  }

  player->x = next_x;
  player->y = next_y;
  player->stats.total_steps++;
  player->stamina -= map->info.step_stamina_cost;
  if (player->stamina < 0) {
    player->stamina = 0;
  }

  if (map->scream_steps > 0) {
    map->scream_steps--;
  }

  snprintf(log->last_event, sizeof(log->last_event),
           "Вы сделали шаг (-%d вын.).", map->info.step_stamina_cost);
  return 1;
}

// Преобразование символа ввода в направление
static enum Direction parse_command(char cmd) {
  switch (cmd) {
  case 'w':
  case 'W':
    return DIR_UP;
  case 's':
  case 'S':
    return DIR_DOWN;
  case 'a':
  case 'A':
    return DIR_LEFT;
  case 'd':
  case 'D':
    return DIR_RIGHT;
  case 'r':
  case 'R':
    return DIR_SCREAM;
  case 'm':
  case 'M':
    return DIR_SKETCH;
  case 'q':
  case 'Q':
    return DIR_QUIT;
  default:
    return DIR_NONE;
  }
}

// Главный цикл приключения
void travel(Player *player, char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]) {
  if (!can_start_adventure(player)) {
    return;
  }

  Map *map = create_map(1);
  if (map == NULL) {
    return;
  }

  player->x = map->camp_x;
  player->y = map->camp_y;

  if (map->level_depth > player->stats.max_floor_reached) {
    player->stats.max_floor_reached = map->level_depth;
  }
  time_t floor_start_time = time(NULL);

  AdventureLog log = {0};
  snprintf(log.last_event, sizeof(log.last_event),
           "Вы вошли в локацию: %s (шаг: %d вын., золото: x%d, сущностей: %d).",
           get_biome_name(map->info.biome), map->info.step_stamina_cost,
           map->info.gold_multiplier, map->entity_count);

  while (1) {
    print_map(map, player);
    print_hud(map, player, &log);
    printf("(W|A|S|D) - шаг/действие, "
           "(R) - осмотреться, (M) - зарисовать, (Q) - выход ('^') >>> ");

    char raw_cmd;
    if (!input_char(&raw_cmd)) {
      continue;
    }

    enum Direction dir = parse_command(raw_cmd);
    if (dir == DIR_QUIT) {
      if (player->x == map->camp_x && player->y == map->camp_y) {
        printf("Вы благополучно вернулись домой с %d золота!\n", player->gold);
        save_adventure_report(player->name, player->day, map->level_depth,
                              log.resources_gathered, log.monsters_defeated,
                              "Успешное возвращение");
        free_map(map);
        return;
      }
      snprintf(log.last_event, sizeof(log.last_event),
               "Выйти можно только с клетки лагеря ('^')!");
      continue;
    }

    if (dir == DIR_SCREAM) {
      activate_scream(map, player, &log);
      continue;
    }

    if (dir == DIR_SKETCH) {
      sketch_current_floor(map, player, &log);
    } else {
      int dx = 0, dy = 0;
      if (dir == DIR_UP) {
        dy = -1;
      } else if (dir == DIR_DOWN) {
        dy = 1;
      } else if (dir == DIR_LEFT) {
        dx = -1;
      } else if (dir == DIR_RIGHT) {
        dx = 1;
      } else {
        snprintf(log.last_event, sizeof(log.last_event),
                 "Неизвестная команда.");
        continue;
      }

      if (!move_hero(&map, player, dx, dy, item_names, &log,
                     &floor_start_time)) {
        return;
      }
    }

    // Проверка на поражение/обморок (HP == 0, выносливость == 0 или 02:00 ночи)
    if (player->hp <= 0 || player->stamina <= 0 || player->hour == NIGHT_HOUR) {
      handle_faint(map, player, &log);
      return;
    }
  }
}
