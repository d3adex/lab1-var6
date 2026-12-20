#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Проверка корректности загруженных данных персонажа
static int is_valid_player(const Player *p) {
  if (p->name[0] == '\0') {
    return 0;
  }
  if (p->max_hp <= 0 || p->hp < 0 || p->hp > p->max_hp) {
    return 0;
  }
  if (p->max_stamina <= 0 || p->stamina < 0 || p->stamina > p->max_stamina) {
    return 0;
  }
  if (p->attack < 0 || p->defense < 0 || p->gold < 0 || p->sketched_maps < 0) {
    return 0;
  }
  if (p->day < 1 || p->hour < 0 || p->hour >= HOURS_IN_DAY) {
    return 0;
  }
  if (p->inventory_size != MAX_ITEMS) {
    return 0;
  }
  for (int i = 0; i < p->inventory_size; i++) {
    if (p->inventory[i] < 0 || p->inventory[i] >= MAX_ITEMS) {
      return 0;
    }
  }

  if (p->stats.total_steps < 0 || p->stats.trees_chopped < 0 ||
      p->stats.rocks_mined < 0 || p->stats.heals_collected < 0 ||
      p->stats.monsters_defeated < 0 || p->stats.max_floor_reached < 0 ||
      p->stats.max_damage_dealt < 0 || p->stats.max_damage_taken < 0 ||
      p->stats.best_floor_time_sec < NO_FLOOR_RECORD ||
      p->stats.total_play_time_sec < 0) {
    return 0;
  }

  return 1;
}

// Начисление пассивного дохода фермы за время отсутствия игрока (Вариант 6)
static void apply_offline_progress(Player *player, time_t saved_time) {
  double diff_sec = difftime(time(NULL), saved_time);
  if (diff_sec < SECONDS_IN_MINUTE) {
    return;
  }

  long long minutes_away = (long long)(diff_sec / SECONDS_IN_MINUTE);
  long long paid_minutes = minutes_away;
  if (paid_minutes > OFFLINE_MAX_MINUTES) {
    paid_minutes = OFFLINE_MAX_MINUTES;
  }

  int earned_gold = (int)(paid_minutes * OFFLINE_GOLD_PER_MINUTE);
  player->gold += earned_gold;

  if (minutes_away > OFFLINE_MAX_MINUTES) {
    printf("Вы отсутствовали %lld минут (учтено максимум %d ч.). "
           "Ваша ферма заработала %d золота!\n",
           minutes_away, OFFLINE_MAX_HOURS, earned_gold);
  } else {
    printf("Вы отсутствовали %lld минут. Ваша ферма заработала %d золота!\n",
           minutes_away, earned_gold);
  }
}

// Сохранение персонажа, статистики и метки времени в файл
int save_player(const Player *player, const char *filename) {
  if (!check_player_exists(player)) {
    return 0;
  }
  if (filename == NULL || filename[0] == '\0') {
    printf("Ошибка: не указано имя файла сохранения.\n");
    return 0;
  }

  FILE *file = fopen(filename, "w");
  if (file == NULL) {
    printf("Ошибка: не удалось открыть файл \"%s\" для записи.\n", filename);
    return 0;
  }

  time_t save_time = time(NULL);

  fprintf(file, "%s\n", SAVE_HEADER);
  fprintf(file, "%s\n", player->name);
  fprintf(file, "%d %d %d %d %d %d\n", player->hp, player->max_hp,
          player->stamina, player->max_stamina, player->attack,
          player->defense);
  fprintf(file, "%d %d %d %d\n", player->gold, player->sketched_maps,
          player->day, player->hour);
  fprintf(file, "%d\n", player->inventory_size);
  for (int i = 0; i < player->inventory_size; i++) {
    fprintf(file, "%d ", player->inventory[i]);
  }
  fprintf(file, "\n");

  fprintf(file, "%d %d %d %d %d\n", player->stats.total_steps,
          player->stats.trees_chopped, player->stats.rocks_mined,
          player->stats.heals_collected, player->stats.monsters_defeated);
  fprintf(file, "%d %d %d %d %d\n", player->stats.max_floor_reached,
          player->stats.max_damage_dealt, player->stats.max_damage_taken,
          player->stats.best_floor_time_sec, get_total_play_time(player));
  fprintf(file, "%lld\n", (long long)save_time);

  fclose(file);
  printf("Персонаж %s успешно сохранён в \"%s\"!\n", player->name, filename);
  return 1;
}

// Загрузка персонажа, статистики и начисление офлайн-дохода
int load_player(Player **player, const char *filename) {
  if (player == NULL || filename == NULL || filename[0] == '\0') {
    printf("Ошибка: не указано имя файла сохранения.\n");
    return 0;
  }

  FILE *file = fopen(filename, "r");
  if (file == NULL) {
    printf("Ошибка: файл сохранения \"%s\" не найден.\n", filename);
    return 0;
  }

  char buf[SAVE_BUF_LEN];
  if (fgets(buf, sizeof(buf), file) == NULL) {
    printf("Ошибка: файл \"%s\" пуст или повреждён.\n", filename);
    fclose(file);
    return 0;
  }
  trim_newline(buf);
  if (strcmp(buf, SAVE_HEADER) != 0) {
    printf("Ошибка: неверный формат файла \"%s\".\n", filename);
    fclose(file);
    return 0;
  }

  if (fgets(buf, sizeof(buf), file) == NULL) {
    printf("Ошибка: не удалось прочитать имя персонажа из \"%s\".\n", filename);
    fclose(file);
    return 0;
  }
  trim_newline(buf);
  if (buf[0] == '\0' || strlen(buf) > MAX_NAME_LEN) {
    printf("Ошибка: некорректное имя персонажа в файле \"%s\".\n", filename);
    fclose(file);
    return 0;
  }

  Player temp = {0};
  strcpy(temp.name, buf);

  if (fscanf(file, "%d %d %d %d %d %d", &temp.hp, &temp.max_hp, &temp.stamina,
             &temp.max_stamina, &temp.attack, &temp.defense) != 6 ||
      fscanf(file, "%d %d %d %d", &temp.gold, &temp.sketched_maps, &temp.day,
             &temp.hour) != 4 ||
      fscanf(file, "%d", &temp.inventory_size) != 1 ||
      temp.inventory_size != MAX_ITEMS) {
    printf("Ошибка: повреждены параметры персонажа в файле \"%s\".\n",
           filename);
    fclose(file);
    return 0;
  }

  for (int i = 0; i < temp.inventory_size; i++) {
    if (fscanf(file, "%d", &temp.inventory[i]) != 1) {
      printf("Ошибка: повреждён инвентарь в файле \"%s\".\n", filename);
      fclose(file);
      return 0;
    }
  }

  long long saved_time = 0;
  if (fscanf(file, "%d %d %d %d %d", &temp.stats.total_steps,
             &temp.stats.trees_chopped, &temp.stats.rocks_mined,
             &temp.stats.heals_collected, &temp.stats.monsters_defeated) != 5 ||
      fscanf(file, "%d %d %d %d %d", &temp.stats.max_floor_reached,
             &temp.stats.max_damage_dealt, &temp.stats.max_damage_taken,
             &temp.stats.best_floor_time_sec,
             &temp.stats.total_play_time_sec) != 5 ||
      fscanf(file, "%lld", &saved_time) != 1) {
    printf("Ошибка: повреждена статистика или время сохранения в файле "
           "\"%s\".\n",
           filename);
    fclose(file);
    return 0;
  }

  fclose(file);

  if (!is_valid_player(&temp) || saved_time <= 0) {
    printf("Ошибка: некорректные значения в файле \"%s\".\n", filename);
    return 0;
  }

  Player *loaded = malloc(sizeof(Player));
  if (loaded == NULL) {
    printf("Ошибка выделения памяти при загрузке персонажа.\n");
    return 0;
  }

  if (*player != NULL) {
    free_player(*player);
    *player = NULL;
  }

  *loaded = temp;
  loaded->x = 0;
  loaded->y = 0;
  loaded->session_start_time = time(NULL);
  *player = loaded;

  printf("Персонаж %s успешно загружен из \"%s\"!\n", (*player)->name,
         filename);
  apply_offline_progress(*player, (time_t)saved_time);
  return 1;
}
