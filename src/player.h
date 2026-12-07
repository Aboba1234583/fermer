#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"

#define INVENTORY_SIZE 10

typedef struct {
    int steps_taken;
    int resources_collected;
    int heal_collected;
    int monsters_killed;
    int max_depth;
    int max_damage_dealt;
    int max_damage_received;
    int min_floor_time;
    long total_play_time;
} Stats;

typedef struct {
    char name[MAX_NAME_LEN];
    int hp, max_hp;
    int stamina, max_stamina;
    int gold;
    int x, y;
    int attack;
    int defense;
    int inventory[INVENTORY_SIZE];
    Stats stats;
} Player;

Player* create_player(void);
void free_player(Player **p);
void print_player_stats(const Player *p, int day, int hour, char item_names[][MAX_NAME_LEN]);
void print_statistics(const Player *p);

#endif