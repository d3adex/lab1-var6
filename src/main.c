#include "map.h"
#include "player.h"
#include "save.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MENU_INPUT_LEN 16

enum MenuOption {
  MENU_EXIT = 0,
  MENU_CREATE_PLAYER,
  MENU_PLAYER_CARD,
  MENU_TIME,
  MENU_INVENTORY,
  MENU_PUT_ITEM,
  MENU_DROP_ITEM,
  MENU_WEIGHTS,
  MENU_FIND_ITEM,
  MENU_DIARY,
  MENU_ADVENTURE,
  MENU_CRAFT,
  MENU_SELL_MAPS,
  MENU_SAVE,
  MENU_LOAD,
  MENU_STATS
};

static void print_menu(void) {
  printf("────────────────\n"
         "0 - Выход\n"
         "1 - Создать / пересоздать персонажа\n"
         "2 - Карточка персонажа\n"
         "3 - Время и отдых\n"
         "4 - Посмотреть инвентарь\n"
         "5 - Положить предмет в слот\n"
         "6 - Выбросить предмет\n"
         "7 - Найти тяжести\n"
         "8 - Поиск предмета в рюкзаке по названию\n"
         "9 - Записать состояние в дневник фермера\n"
         "10 - Отправиться в приключение\n"
         "11 - Расшифровать старые записи\n"
         "12 - Продать зарисованные карты\n"
         "S - Сохранить персонажа\n"
         "L - Загрузить персонажа\n"
         "P - Показать статистику\n"
         "Введи действие (0-12, S, L, P): ");
}

static int read_menu_choice(int *choice) {
  char input[MENU_INPUT_LEN];
  read_string(input, sizeof(input));

  if (strcmp(input, "S") == 0 || strcmp(input, "s") == 0) {
    *choice = MENU_SAVE;
    return 1;
  }
  if (strcmp(input, "L") == 0 || strcmp(input, "l") == 0) {
    *choice = MENU_LOAD;
    return 1;
  }
  if (strcmp(input, "P") == 0 || strcmp(input, "p") == 0) {
    *choice = MENU_STATS;
    return 1;
  }

  int num = -1;
  char extra = '\0';
  if (sscanf(input, "%d %c", &num, &extra) == 1 && num >= MENU_EXIT &&
      num <= MENU_SELL_MAPS) {
    *choice = num;
    return 1;
  }

  printf("Неверный пункт меню (0-12, S, L, P)\n");
  return 0;
}

static void handle_menu_choice(int choice, Player **player,
                               char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN]) {
  switch (choice) {
  case MENU_CREATE_PLAYER:
    recreate_player(player);
    break;
  case MENU_PLAYER_CARD:
    print_player_card(*player, item_names);
    break;
  case MENU_TIME:
    manage_time_menu(*player);
    break;
  case MENU_INVENTORY:
    check_inventory(*player, item_names);
    break;
  case MENU_PUT_ITEM:
    put_item_in_slot(*player, item_names);
    break;
  case MENU_DROP_ITEM:
    drop_item(*player, item_names);
    break;
  case MENU_WEIGHTS:
    check_weights(*player, item_names);
    break;
  case MENU_FIND_ITEM:
    find_item_by_name(*player, item_names);
    break;
  case MENU_DIARY:
    player_save_diary(*player, item_names);
    break;
  case MENU_ADVENTURE:
    travel(*player, item_names);
    break;
  case MENU_CRAFT:
    player_check_recipes(*player, item_names);
    break;
  case MENU_SELL_MAPS:
    sell_sketched_maps(*player);
    break;
  case MENU_SAVE:
    save_player(*player, DEFAULT_SAVE_FILE);
    break;
  case MENU_LOAD:
    load_player(player, DEFAULT_SAVE_FILE);
    break;
  case MENU_STATS:
    print_player_stats(*player);
    break;
  case MENU_EXIT:
    printf("Ну пока\n");
    break;
  default:
    printf("Неверный пункт меню (0-12, S, L, P)\n");
    break;
  }
}

int main(int argc, char *argv[]) {
  srand((unsigned int)time(NULL));

  char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN];
  load_items(item_names);

  Player *player = NULL;
  if (argc > 1) {
    printf("Загружаем профиль из файла: %s\n", argv[1]);
    if (load_player(&player, argv[1])) {
      printf("С возвращением, %s! Вы готовы к бою.\n", player->name);
    } else {
      printf("Запуск в обычном режиме.\n");
    }
  }

  int task_num = -1;

  do {
    print_menu();
    if (!read_menu_choice(&task_num)) {
      continue;
    }
    handle_menu_choice(task_num, &player, item_names);
  } while (task_num != MENU_EXIT);

  if (player != NULL) {
    free_player(player);
  }

  return 0;
}
