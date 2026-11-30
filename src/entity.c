#include "entity.h"

Entity create_entity(EntityType type, int x, int y, int depth) {
    Entity e;
    e.type = type;
    e.x = x; e.y = y;
    e.is_alive = 1;

    if (type == ENT_TREE) {
        e.symbol = 'T'; e.max_hp = 10; e.hp = 10; e.attack = 0; e.drop_item_id = 1;
    } else if (type == ENT_ROCK) {
        e.symbol = 'R'; e.max_hp = 15; e.hp = 15; e.attack = 0; e.drop_item_id = 2;
    } else if (type == ENT_HEAL) {
        e.symbol = '+'; e.max_hp = 1; e.hp = 1; e.attack = 0; e.drop_item_id = 0;
    } else if (type == ENT_MONSTER) {
        e.symbol = 'M'; e.max_hp = 20; e.hp = 20; e.attack = 10; e.drop_item_id = 3;
    } else if (type == ENT_BOSS) {
        e.symbol = 'B'; e.max_hp = 20 * BOSS_MULTIPLIER; e.hp = e.max_hp; e.attack = 10 * BOSS_MULTIPLIER; e.drop_item_id = 9;
    }

    // Рост статов с каждым этажом (для монстров и боссов)
    if (type == ENT_MONSTER || type == ENT_BOSS) {
        int multiplier = depth * HP_MULTIPLIER;
        e.max_hp *= multiplier;
        e.hp = e.max_hp;
        e.attack += depth * 2;
    }

    return e;
}