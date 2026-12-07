#include "save.h"
#include <time.h>

void backup_save(const char *filename) {
    FILE *src = fopen(filename, "r");
    if (src == NULL) return;

    FILE *dst = fopen("save.bak", "w");
    if (dst == NULL) { fclose(src); return; }

    char ch;
    while ((ch = fgetc(src)) != EOF) {
        fputc(ch, dst);
    }
    fclose(src);
    fclose(dst);
    printf("[СИСТЕМА] Старое сохранение скопировано в save.bak\n");
}

void save_game(Player *p, int day, int hour, const char *filename) {
    if (p == NULL) { printf("Нечего сохранять!\n"); return; }

    backup_save(filename);

    FILE *file = fopen(filename, "w");
    if (file == NULL) { printf("Ошибка открытия файла для записи!\n"); return; }

    fprintf(file, "%s\n", p->name);
    fprintf(file, "%d %d %d %d %d %d %d %d\n", p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, p->x, p->y, p->attack);
    fprintf(file, "%d\n", p->defense);
    
    for (int i = 0; i < INVENTORY_SIZE; i++) fprintf(file, "%d ", p->inventory[i]);
    fprintf(file, "\n");

    fprintf(file, "%d %d %d %d %d %d %d %d %ld\n", 
            p->stats.steps_taken, p->stats.resources_collected, p->stats.heal_collected,
            p->stats.monsters_killed, p->stats.max_depth, p->stats.max_damage_dealt,
            p->stats.max_damage_received, p->stats.min_floor_time, p->stats.total_play_time);

    fprintf(file, "%d %d\n", day, hour);
    fprintf(file, "%ld\n", time(NULL));

    fclose(file);
    printf("[СИСТЕМА] Игра сохранена в %s\n", filename);
}

Player* load_game(int *day, int *hour, const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) { printf("Файл %s не найден!\n", filename); return NULL; }

    Player *p = (Player*)malloc(sizeof(Player));
    if (p == NULL) { fclose(file); return NULL; }

    if (fscanf(file, "%31s", p->name) != 1) { free(p); fclose(file); return NULL; }
    if (fscanf(file, "%d %d %d %d %d %d %d %d", &p->hp, &p->max_hp, &p->stamina, &p->max_stamina, &p->gold, &p->x, &p->y, &p->attack) != 8) { free(p); fclose(file); return NULL; }
    if (fscanf(file, "%d", &p->defense) != 1) { free(p); fclose(file); return NULL; }

    for (int i = 0; i < INVENTORY_SIZE; i++) fscanf(file, "%d", &p->inventory[i]);

    fscanf(file, "%d %d %d %d %d %d %d %d %ld", 
           &p->stats.steps_taken, &p->stats.resources_collected, &p->stats.heal_collected,
           &p->stats.monsters_killed, &p->stats.max_depth, &p->stats.max_damage_dealt,
           &p->stats.max_damage_received, &p->stats.min_floor_time, &p->stats.total_play_time);

    fscanf(file, "%d %d", day, hour);
    
    long last_save_time;
    fscanf(file, "%ld", &last_save_time);

    fclose(file);

    printf("[СИСТЕМА] Игрок %s успешно загружен!\n", p->name);
    return p;
}