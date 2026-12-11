#include "player.h"

Player* create_player(void) {
    Player *p = (Player*)malloc(sizeof(Player));
    if (p == NULL) { printf("Ошибка памяти!\n"); exit(1); }
    get_string_input("Введите имя фермера: ", p->name, sizeof(p->name));
    if (strlen(p->name) == 0) strcpy(p->name, "Безымянный");
    
    p->max_hp = 100; p->hp = 100;
    p->max_stamina = 50; p->stamina = 50;
    p->gold = 0;
    p->x = 0; p->y = 0;
    p->attack = 5;
    p->defense = 2;
    
    int default_inv[INVENTORY_SIZE] = {4, 6, 0, 2, 0, 3, 8, 0, 1, 0};
    for (int i = 0; i < INVENTORY_SIZE; i++) p->inventory[i] = default_inv[i];

    p->stats.steps_taken = 0;
    p->stats.resources_collected = 0;
    p->stats.heal_collected = 0;
    p->stats.monsters_killed = 0;
    p->stats.max_depth = 1;
    p->stats.max_damage_dealt = 0;
    p->stats.max_damage_received = 0;
    p->stats.min_floor_time = 999999;
    p->stats.total_play_time = 0;
    
    printf("Создан персонаж: %s (Адрес: %p)\n", p->name, (void*)p);
    return p;
}

void free_player(Player **p) {
    if (p != NULL && *p != NULL) {
        print_statistics(*p);
        printf("Память структуры по адресу %p освобождена\n", (void*)*p);
        free(*p);
        *p = NULL;
    }
}

void print_player_stats(const Player *p, int day, int hour, char item_names[][MAX_NAME_LEN]) {
    if (p == NULL) { printf("Персонаж не создан!\n"); return; }
    printf("\n=== Карточка ===\nИмя: %s\nHP: %d/%d | Силы: %d/%d | Золото: %d\nАтака: %d | Защита: %d\nВремя: День %d, %02d:00\n", 
           p->name, p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, p->attack, p->defense, day, hour);
    print_inventory(p->inventory, item_names, INVENTORY_SIZE);
}

void print_statistics(const Player *p) {
    if (p == NULL) return;
    printf("\n=== СТАТИСТИКА ПЕРСОНАЖА ===\n");
    printf("Шагов сделано: %d\n", p->stats.steps_taken);
    printf("Ресурсов добыто: %d\n", p->stats.resources_collected);
    printf("Аптечек собрано: %d\n", p->stats.heal_collected);
    printf("Монстров убито: %d\n", p->stats.monsters_killed);
    printf("Макс. этаж: %d\n", p->stats.max_depth);
    printf("Макс. нанесённый урон: %d\n", p->stats.max_damage_dealt);
    printf("Макс. полученный урон: %d\n", p->stats.max_damage_received);
    printf("Рекорд скорости этажа: %d сек.\n", p->stats.min_floor_time);
    printf("Суммарное время в игре: %ld сек.\n", p->stats.total_play_time);
    printf("============================\n");
}