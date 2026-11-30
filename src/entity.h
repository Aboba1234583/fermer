#ifndef ENTITY_H
#define ENTITY_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ENTITIES 200
#define ENTITY_DENSITY 10 
#define HP_MULTIPLIER 1.5 
#define BOSS_MULTIPLIER 3 

typedef enum {
    ENT_TREE, 
    ENT_ROCK, 
    ENT_HEAL, 
    ENT_MONSTER, 
    ENT_BOSS
} EntityType;

typedef struct {
    EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack;
    int drop_item_id;
    int is_alive;
} Entity;

Entity create_entity(EntityType type, int x, int y, int depth);
Entity* generate_entities(int* count, int width, int height, int depth);
void free_entities(Entity** entities, int count);

#endif