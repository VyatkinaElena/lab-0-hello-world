#define _CRT_SECURE_NO_WARNINGS
#include "save.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

/* Контрольная сумма: хэш имени + взвешенные суммы полей */
unsigned int calc_checksum(const struct Player* p, const struct GameTime* t) {
    unsigned int sum = 5381u;
    for (const char* c = p->name; *c; c++)
        sum = sum * 31u + (unsigned char)*c;

    sum += (unsigned)p->hp * 17u;
    sum += (unsigned)p->max_hp * 19u;
    sum += (unsigned)p->stamina * 23u;
    sum += (unsigned)p->max_stamina * 29u;
    sum += (unsigned)p->gold * 31u;
    sum += (unsigned)p->attack * 37u;
    sum += (unsigned)p->defense * 41u;
    sum += (unsigned)t->day * 43u;
    sum += (unsigned)t->hour * 47u;

    for (int i = 0; i < INVENTORY_SIZE; i++)
        sum += (unsigned)p->inventory[i] * (53u + (unsigned)i);

    sum += (unsigned)p->stats.steps * 101u;
    sum += (unsigned)p->stats.wood_mined * 103u;
    sum += (unsigned)p->stats.stone_mined * 107u;
    sum += (unsigned)p->stats.potions * 109u;
    sum += (unsigned)p->stats.kills * 113u;
    sum += (unsigned)p->stats.max_depth * 127u;
    sum += (unsigned)p->stats.max_dealt * 131u;
    sum += (unsigned)p->stats.max_taken * 137u;
    sum += (unsigned)(p->stats.best_floor * 10.0 + 0.5) * 139u;
    sum += (unsigned)(p->stats.total_time * 10.0 + 0.5) * 149u;
    return sum;
}

/* Округление до 0.1 сек, чтобы файл и контрольная сумма совпадали точно */
static double round_tenth(double v) {
    return (double)((int)(v * 10.0 + 0.5)) / 10.0;
}

int save_game(const char* filename, const struct Player* p, const struct GameTime* t) {
    if (filename == NULL || p == NULL || t == NULL) return 0;

    /* копия: время текущей сессии дописываем к накопленному,
       живого игрока не трогаем, иначе посчитаем его дважды */
    struct Player tmp = *p;
    tmp.stats.total_time += difftime(time(NULL), tmp.session_start);
    tmp.stats.best_floor = round_tenth(tmp.stats.best_floor);
    tmp.stats.total_time = round_tenth(tmp.stats.total_time);

    FILE* f = fopen(filename, "w");
    if (f == NULL) {
        printf("Ошибка: не удалось открыть %s для записи\n", filename);
        return 0;
    }

    fprintf(f, "%s\n", SAVE_MAGIC);
    fprintf(f, "name=%s\n", tmp.name);
    fprintf(f, "hp=%d\n", tmp.hp);
    fprintf(f, "max_hp=%d\n", tmp.max_hp);
    fprintf(f, "stamina=%d\n", tmp.stamina);
    fprintf(f, "max_stamina=%d\n", tmp.max_stamina);
    fprintf(f, "gold=%d\n", tmp.gold);
    fprintf(f, "attack=%d\n", tmp.attack);
    fprintf(f, "defense=%d\n", tmp.defense);
    fprintf(f, "day=%d\n", t->day);
    fprintf(f, "hour=%d\n", t->hour);
    fprintf(f, "inventory=");
    for (int i = 0; i < INVENTORY_SIZE; i++) fprintf(f, "%d ", tmp.inventory[i]);
    fprintf(f, "\n");
    fprintf(f, "steps=%d\n", tmp.stats.steps);
    fprintf(f, "wood_mined=%d\n", tmp.stats.wood_mined);
    fprintf(f, "stone_mined=%d\n", tmp.stats.stone_mined);
    fprintf(f, "potions=%d\n", tmp.stats.potions);
    fprintf(f, "kills=%d\n", tmp.stats.kills);
    fprintf(f, "max_depth=%d\n", tmp.stats.max_depth);
    fprintf(f, "max_dealt=%d\n", tmp.stats.max_dealt);
    fprintf(f, "max_taken=%d\n", tmp.stats.max_taken);
    fprintf(f, "best_floor=%.1f\n", tmp.stats.best_floor);
    fprintf(f, "total_time=%.1f\n", tmp.stats.total_time);
    fprintf(f, "checksum=%u\n", calc_checksum(&tmp, t));

    fclose(f);
    printf("Игра сохранена в %s\n", filename);
    return 1;
}

struct Player* load_game(const char* filename, struct GameTime* t, int* ok) {
    *ok = 0;

    FILE* f = fopen(filename, "r");
    if (f == NULL) {
        printf("Ошибка: файл сохранения \"%s\" не найден\n", filename);
        return NULL;
    }

    char line[MAX_LINE_LEN];
    if (fgets(line, sizeof(line), f) == NULL ||
        strncmp(line, SAVE_MAGIC, strlen(SAVE_MAGIC)) != 0) {
        printf("Ошибка: файл повреждён (неверный формат)!\n");
        fclose(f);
        return NULL;
    }

    struct Player* p = calloc(1, sizeof(struct Player));
    if (p == NULL) { fclose(f); return NULL; }

    struct GameTime loaded_time = { 1, 8 };
    unsigned int saved_sum = 0;

    while (fgets(line, sizeof(line), f) != NULL) {
        char key[32], value[80];
        if (sscanf(line, "%31[^=]=%79[^\n]", key, value) != 2) continue;

        if (strcmp(key, "name") == 0) {
            strncpy(p->name, value, MAX_NAME_LEN - 1);
            p->name[MAX_NAME_LEN - 1] = '\0';
        }
        else if (strcmp(key, "hp") == 0)          p->hp = atoi(value);
        else if (strcmp(key, "max_hp") == 0)      p->max_hp = atoi(value);
        else if (strcmp(key, "stamina") == 0)     p->stamina = atoi(value);
        else if (strcmp(key, "max_stamina") == 0) p->max_stamina = atoi(value);
        else if (strcmp(key, "gold") == 0)        p->gold = atoi(value);
        else if (strcmp(key, "attack") == 0)      p->attack = atoi(value);
        else if (strcmp(key, "defense") == 0)     p->defense = atoi(value);
        else if (strcmp(key, "day") == 0)         loaded_time.day = atoi(value);
        else if (strcmp(key, "hour") == 0)        loaded_time.hour = atoi(value);
        else if (strcmp(key, "inventory") == 0) {
            char* pos = value; int idx = 0, off = 0;
            while (idx < INVENTORY_SIZE && sscanf(pos, "%d%n", &p->inventory[idx], &off) == 1) {
                pos += off; idx++;
            }
        }
        else if (strcmp(key, "steps") == 0)       p->stats.steps = atoi(value);
        else if (strcmp(key, "wood_mined") == 0)  p->stats.wood_mined = atoi(value);
        else if (strcmp(key, "stone_mined") == 0) p->stats.stone_mined = atoi(value);
        else if (strcmp(key, "potions") == 0)     p->stats.potions = atoi(value);
        else if (strcmp(key, "kills") == 0)       p->stats.kills = atoi(value);
        else if (strcmp(key, "max_depth") == 0)   p->stats.max_depth = atoi(value);
        else if (strcmp(key, "max_dealt") == 0)   p->stats.max_dealt = atoi(value);
        else if (strcmp(key, "max_taken") == 0)   p->stats.max_taken = atoi(value);
        else if (strcmp(key, "best_floor") == 0)  p->stats.best_floor = atof(value);
        else if (strcmp(key, "total_time") == 0)  p->stats.total_time = atof(value);
        else if (strcmp(key, "checksum") == 0)    saved_sum = (unsigned)strtoul(value, NULL, 10);
    }
    fclose(f);

    if (calc_checksum(p, &loaded_time) != saved_sum) {
        printf("Внимание! Файл сохранения был изменён читером!\n");
        printf("Память структуры по адресу %p освобождена\n", (void*)p);
        free(p);
        return NULL;
    }

    *t = loaded_time;   /* время переносим только после успешной проверки */
    *ok = 1;
    printf("Персонаж \"%s\" успешно загружен!\n", p->name);
    return p;
}

void print_stats(const struct Player* p) {
    if (p == NULL) { printf("Персонаж не создан.\n"); return; }
    const struct Stats* s = &p->stats;
    double now = s->total_time + difftime(time(NULL), p->session_start);

    printf("=== Личное дело: %s ===\n", p->name);
    printf("Шагов в подземелье:     %d\n", s->steps);
    printf("Дерева добыто:          %d\n", s->wood_mined);
    printf("Камня добыто:           %d\n", s->stone_mined);
    printf("Аптечек собрано:        %d\n", s->potions);
    printf("Врагов побеждено:       %d\n", s->kills);
    printf("Рекорд глубины:         %d\n", s->max_depth);
    printf("Макс. нанесённый урон:  %d\n", s->max_dealt);
    printf("Макс. полученный урон:  %d\n", s->max_taken);
    if (s->best_floor > 0)
        printf("Рекорд этажа:           %.1f сек\n", s->best_floor);
    printf("Время в игре:           %.0f сек (%.1f мин)\n", now, now / 60.0);
}
