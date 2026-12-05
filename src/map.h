#ifndef MAP_H
#define MAP_H
#include "player.h"
#include "entity.h"

#define MAP_MIN_SIZE 5
#define MAP_MAX_SIZE 30
#define EMPTY '.'
#define PLAYER_SYM '@'
#define PORTAL 'P'
#define BASE_GOLD_MULTIPLIER 10

typedef enum {
    BIOME_HEATH, BIOME_SWAMP, BIOME_RUINS, BIOME_CAVE
} Biome;

typedef struct {
    char **grid;
    int height;
    int width;
    int depth;
    Biome biome;
    Entity *entities;
    int entity_count;
} Map;

Map* create_map(int depth);
void free_map(Map **m);
void generate_map(Map *m, Player *p);
void adventure_mode(Player **p_ptr, int *current_day, int *current_hour, char item_names[][MAX_NAME_LEN]);

#endif