#include "entity.h"

Entity create_entity(EntityType type, int x, int y, int depth) {
    Entity e;
    e.type = type;
    e.x = x; e.y = y;
    e.is_alive = 1;

    if (type == ENT_TREE) { e.symbol = 'T'; e.max_hp = 10 + (depth * 5); e.hp = e.max_hp; e.attack = 0; e.drop_item_id = 1; }
    else if (type == ENT_ROCK) { e.symbol = 'R'; e.max_hp = 15 + (depth * 5); e.hp = e.max_hp; e.attack = 0; e.drop_item_id = 2; }
    else if (type == ENT_HEAL) { e.symbol = '+'; e.max_hp = 1; e.hp = 1; e.attack = 0; e.drop_item_id = 0; }
    else if (type == ENT_MONSTER) { e.symbol = 'M'; e.max_hp = 20 + (depth * 5); e.hp = 20; e.attack = 10 + (depth * 5); e.drop_item_id = 3; }
    else if (type == ENT_BOSS) { e.symbol = 'B'; e.max_hp = 20 * BOSS_MULTIPLIER; e.hp = e.max_hp; e.attack = 10 * BOSS_MULTIPLIER; e.drop_item_id = 9; }

    return e;
}

Entity* generate_entities(int* count, int width, int height, int depth) {
    int max_objs = (width * height * ENTITY_DENSITY) / 100;
    *count = 0;
    Entity* entities = (Entity*)malloc(max_objs * sizeof(Entity));
    if (entities == NULL) return NULL;

    for (int i = 0; i < max_objs; i++) {
        int r = rand() % 100;
        EntityType type;
        if (r < 50) type = ENT_TREE;
        else if (r < 75) type = ENT_ROCK;
        else if (r < 85) type = ENT_HEAL;
        else type = ENT_MONSTER;
        
        entities[i] = create_entity(type, 0, 0, depth);
        (*count)++;
    }
    return entities;
}

void free_entities(Entity** entities, int count) {
    if (entities != NULL && *entities != NULL) {
        free(*entities);
        printf("Память массива сущностей по адресу %p освобождена\n", (void*)*entities);
        *entities = NULL;
    }
}