#include "map.h"
#include <time.h>

typedef struct {
    Map *m;
    Player *p;
    int *current_day;
    int *current_hour;
    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    int boss_alive;
    char last_event[256];
    char cell_under;
    int edge_crosses;
    int portal_active;
    int res_collected;
    int monsters_killed;
    int is_running;
} GameState;

void update_monsters(GameState *gs) {
    Map *m = gs->m;
    Player *p = gs->p;

    for (int i = 0; i < m->entity_count; i++) {
        Entity *e = &m->entities[i];
        if (e->type != ENT_MONSTER || !e->is_alive) continue;

        int dir = rand() % 4;
        int new_x = e->x;
        int new_y = e->y;

        if (dir == 0) new_y--;
        else if (dir == 1) new_y++;
        else if (dir == 2) new_x--;
        else if (dir == 3) new_x++;

        if (new_x < 0 || new_x >= m->width || new_y < 0 || new_y >= m->height) continue;

        char cell = m->grid[new_y][new_x];
        if (cell == 'T' || cell == 'R' || cell == 'X' || cell == 'P') {
            int other_idx = -1;
            for (int j = 0; j < m->entity_count; j++) {
                if (j != i && m->entities[j].is_alive && m->entities[j].x == new_x && m->entities[j].y == new_y) {
                    other_idx = j; break;
                }
            }
            if (other_idx != -1) {
                Entity *other = &m->entities[other_idx];
                if (other->type == ENT_TREE || other->type == ENT_ROCK) {
                    other->hp -= e->attack;
                    if (other->hp <= 0) {
                        other->is_alive = 0;
                        m->grid[other->y][other->x] = EMPTY;
                    }
                    snprintf(gs->last_event, sizeof(gs->last_event), "Монстр атаковал ресурс!");
                }
            }
            continue;
        }

        if (new_x == p->x && new_y == p->y) {
            int dmg = e->attack - (p->defense / 2);
            if (dmg < 1) dmg = 1;
            p->hp -= dmg;
            snprintf(gs->last_event, sizeof(gs->last_event), "Монстр атаковал вас на %d урона!", dmg);
            if (p->hp <= 0) { gs->is_running = 0; return; }
            continue;
        }

        int other_idx = -1;
        for (int j = 0; j < m->entity_count; j++) {
            if (j != i && m->entities[j].is_alive && m->entities[j].x == new_x && m->entities[j].y == new_y) {
                other_idx = j; break;
            }
        }

        if (other_idx != -1) {
            Entity *other = &m->entities[other_idx];
            if (other->type == ENT_MONSTER) {
                other->hp -= e->attack;
                e->hp -= other->attack;
                if (other->hp <= 0) { other->is_alive = 0; m->grid[other->y][other->x] = EMPTY; }
                if (e->hp <= 0) { e->is_alive = 0; m->grid[e->y][e->x] = EMPTY; }
                snprintf(gs->last_event, sizeof(gs->last_event), "Монстры подрались!");
            }
            continue;
        }

        if (cell == EMPTY || cell == '+') {
            m->grid[e->y][e->x] = EMPTY;
            e->x = new_x; e->y = new_y;
            m->grid[e->y][e->x] = 'M';

            if (cell == '+') {
                for (int k = 0; k < m->entity_count; k++) {
                    if (m->entities[k].is_alive && m->entities[k].x == new_x && m->entities[k].y == new_y) {
                        m->entities[k].is_alive = 0;
                        break;
                    }
                }
                e->hp += 20;
                if (e->hp > e->max_hp) e->hp = e->max_hp;
            }
        }
    }
}

Map* create_map(int depth) {
    Map *m = (Map*)malloc(sizeof(Map));
    m->depth = depth;
    m->height = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    m->width = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    
    int r = rand() % 100;
    if (r < 25) m->biome = BIOME_HEATH;
    else if (r < 50) m->biome = BIOME_SWAMP;
    else if (r < 75) m->biome = BIOME_RUINS;
    else m->biome = BIOME_CAVE;
    
    m->grid = (char**)malloc(m->height * sizeof(char*));
    for (int i = 0; i < m->height; i++) {
        m->grid[i] = (char*)malloc(m->width * sizeof(char));
        for(int j=0; j<m->width; j++) m->grid[i][j] = EMPTY;
    }
    
    int max_ents = (m->width * m->height * ENTITY_DENSITY) / 100;
    m->entities = (Entity*)malloc(max_ents * sizeof(Entity));
    m->entity_count = 0;
    
    return m;
}

void free_map(Map **m) {
    if (m != NULL && *m != NULL) {
        for (int i = 0; i < (*m)->height; i++) free((*m)->grid[i]);
        free((*m)->grid);
        free_entities(&(*m)->entities, (*m)->entity_count);
        printf("Память карты по адресу %p освобождена\n", (void*)*m);
        free(*m);
        *m = NULL;
    }
}

void generate_map(Map *m, Player *p) {
    int tree_chance = 50;
    if (m->biome == BIOME_HEATH) tree_chance += 15;
    else if (m->biome == BIOME_RUINS) tree_chance -= 15;
    
    int max_objs = (m->height * m->width * ENTITY_DENSITY) / 100;
    for (int i = 0; i < max_objs; i++) {
        int tx = rand() % m->width;
        int ty = rand() % m->height;
        if (m->grid[ty][tx] == EMPTY) {
            int r = rand() % 100;
            EntityType type;
            if (r < tree_chance) type = ENT_TREE;
            else if (r < tree_chance + 25) type = ENT_ROCK;
            else if (r < tree_chance + 35) type = ENT_HEAL;
            else type = ENT_MONSTER;
            
            m->entities[m->entity_count] = create_entity(type, tx, ty, m->depth);
            m->grid[ty][tx] = m->entities[m->entity_count].symbol;
            m->entity_count++;
        }
    }

    if (m->depth % 3 == 0) {
        int px = m->width / 2, py = m->height / 2;
        if(px-1 >= 0) m->grid[py][px-1] = 'X';
        if(px+1 < m->width) m->grid[py][px+1] = 'X';
        if(py-1 >= 0) m->grid[py-1][px] = 'X';
        if(py+1 < m->height) m->grid[py+1][px] = 'X';
        m->grid[py][px] = 'P';
        
        int placed = 0;
        while(!placed) {
            int tx = rand() % m->width, ty = rand() % m->height;
            if (m->grid[ty][tx] == EMPTY) {
                m->entities[m->entity_count] = create_entity(ENT_BOSS, tx, ty, m->depth);
                m->grid[ty][tx] = 'B';
                m->entity_count++;
                placed = 1;
            }
        }
    }

    int h_placed = 0;
    while (!h_placed) {
        int ty = rand() % m->height, tx = rand() % m->width;
        if (m->grid[ty][tx] == EMPTY) { p->y = ty; p->x = tx; h_placed = 1; }
    }
    m->grid[p->y][p->x] = PLAYER_SYM;

    int c_placed = 0;
    while (!c_placed) {
        int ty = rand() % m->height, tx = rand() % m->width;
        if (m->grid[ty][tx] == EMPTY && !(ty == p->y && tx == p->x)) { 
            m->grid[ty][tx] = '^'; 
            c_placed = 1; 
        }
    }
}

void render_game(GameState *gs) {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif

    printf("=== Лес (Этаж: %d) ===\n", gs->m->depth);
    if (gs->m->biome == BIOME_HEATH) printf("Биом: Редколесье\n");
    else if (gs->m->biome == BIOME_SWAMP) printf("Биом: Топь (шаг = 2 стамины)\n");
    else if (gs->m->biome == BIOME_RUINS) printf("Биом: Каменные руины\n");
    else if (gs->m->biome == BIOME_CAVE) printf("Биом: Кристальная пещера (x3 золота)\n");
    
    if (gs->boss_alive) printf("[!] БОСС ЖИВ! Решетка (X) блокирует портал (P).\n");
    printf("HP: %d/%d | Силы: %d/%d | Золото: %d\n", gs->p->hp, gs->p->max_hp, gs->p->stamina, gs->p->max_stamina, gs->p->gold);
    printf("Переходов через край: %d/3\n", gs->edge_crosses);
    
    for (int i = 0; i < gs->m->height; i++) {
        for (int j = 0; j < gs->m->width; j++) {
            if (i == gs->p->y && j == gs->p->x) printf("%c", PLAYER_SYM);
            else printf("%c", gs->m->grid[i][j]);
        }
        printf("\n");
    }
    printf("Последнее событие: %s\n", gs->last_event);
    printf("Ход (W/A/S/D, M-карта, Q-выход): ");
}

char process_input() {
    char action;
    scanf(" %c", &action);
    clear_input_buffer();
    return action;
}

void update_game(GameState *gs, char action) {
    Player *p = gs->p;
    Map *m = gs->m;

    if (action == 'q' || action == 'Q') {
        if (gs->cell_under == '^') { printf("Вы у костра и вернулись на ферму.\n"); gs->is_running = 0; }
        else { snprintf(gs->last_event, sizeof(gs->last_event), "Выход возможен только у костра (^)!"); }
        return;
    }

    if (action == 'm' || action == 'M') {
        if (p->stamina >= 5) { p->stamina -= 5; p->gold += 20; snprintf(gs->last_event, sizeof(gs->last_event), "Карта зарисована! +20 золота."); }
        else { snprintf(gs->last_event, sizeof(gs->last_event), "Не хватает сил на карту!"); }
        return;
    }

    int new_y = p->y, new_x = p->x;
    if (action == 'w' || action == 'W') new_y--;
    else if (action == 's' || action == 'S') new_y++;
    else if (action == 'a' || action == 'A') new_x--;
    else if (action == 'd' || action == 'D') new_x++;
    else return;

    int crossed = 0;
    if (new_y < 0 || new_y >= m->height || new_x < 0 || new_x >= m->width) {
        crossed = 1;
        new_y = (new_y % m->height + m->height) % m->height;
        new_x = (new_x % m->width + m->width) % m->width;
    }

    if (m->grid[new_y][new_x] == 'X') {
        snprintf(gs->last_event, sizeof(gs->last_event), "Путь заблокирован решеткой! Убейте Босса.");
        return;
    }

    int entity_idx = -1;
    for (int i = 0; i < m->entity_count; i++) {
        if (m->entities[i].is_alive && m->entities[i].x == new_x && m->entities[i].y == new_y) {
            entity_idx = i; break;
        }
    }

    if (entity_idx != -1) {
        Entity *e = &m->entities[entity_idx];
        p->stamina -= 2;
        if (p->stamina <= 0) {
            snprintf(gs->last_event, sizeof(gs->last_event), "Вы истощены и потеряли сознание...");
            gs->is_running = 0; return;
        }
        
        if (e->type == ENT_BOSS) {
            int dmg_to_boss = p->attack;
            int dmg_to_player = e->attack - (p->defense / 2);
            if (dmg_to_player < 1) dmg_to_player = 1;
            
            if (dmg_to_boss > p->stats.max_damage_dealt) p->stats.max_damage_dealt = dmg_to_boss;
            if (dmg_to_player > p->stats.max_damage_received) p->stats.max_damage_received = dmg_to_player;
            
            e->hp -= dmg_to_boss; p->hp -= dmg_to_player;
            snprintf(gs->last_event, sizeof(gs->last_event), "Бой с Боссом! Вы нанесли %d, получили %d.", dmg_to_boss, dmg_to_player);
            if (e->hp <= 0) {
                snprintf(gs->last_event, sizeof(gs->last_event), "БОСС ПОВЕРЖЕН! Решетка снята, +%d золота.", 100 * m->depth);
                e->is_alive = 0; m->grid[e->y][e->x] = EMPTY; p->gold += 100 * m->depth; gs->boss_alive = 0;
                for(int i=0; i<m->height; i++) for(int j=0; j<m->width; j++) if(m->grid[i][j] == 'X') m->grid[i][j] = EMPTY;
                for(int i=0; i<10; i++) if(p->inventory[i] == 0) { p->inventory[i] = e->drop_item_id; break; }
                gs->monsters_killed++;
                p->stats.monsters_killed++;
            } else if (p->hp <= 0) {
                snprintf(gs->last_event, sizeof(gs->last_event), "Вас убили..."); gs->is_running = 0;
            }
        } 
        else if (e->type == ENT_TREE || e->type == ENT_ROCK) {
            e->hp -= p->attack;
            snprintf(gs->last_event, sizeof(gs->last_event), "Вы ударили ресурс на %d.", p->attack);
            if (e->hp <= 0) {
                int added = 0;
                for(int i=0; i<10; i++) if(p->inventory[i] == 0) { p->inventory[i] = e->drop_item_id; added = 1; break; }
                if (added) snprintf(gs->last_event, sizeof(gs->last_event), "Ресурс разрушен! Получено: %s", gs->item_names[e->drop_item_id]);
                else snprintf(gs->last_event, sizeof(gs->last_event), "Рюкзак полон!");
                e->is_alive = 0; m->grid[e->y][e->x] = EMPTY;
                gs->res_collected++;
                p->stats.resources_collected++;
            }
        }
        else if (e->type == ENT_HEAL) {
            p->hp += 20; if (p->hp > p->max_hp) p->hp = p->max_hp;
            snprintf(gs->last_event, sizeof(gs->last_event), "Аптечка! +20 HP.");
            e->is_alive = 0; m->grid[e->y][e->x] = EMPTY;
            p->stats.heal_collected++;
        }
        else if (e->type == ENT_MONSTER) {
            int dmg_to_monster = p->attack;
            int dmg_to_player = e->attack - (p->defense / 2);
            if (dmg_to_player < 1) dmg_to_player = 1;
            
            if (dmg_to_monster > p->stats.max_damage_dealt) p->stats.max_damage_dealt = dmg_to_monster;
            if (dmg_to_player > p->stats.max_damage_received) p->stats.max_damage_received = dmg_to_player;
            
            e->hp -= dmg_to_monster; p->hp -= dmg_to_player;
            snprintf(gs->last_event, sizeof(gs->last_event), "Бой с монстром! Вы нанесли %d, получили %d.", dmg_to_monster, dmg_to_player);
            if (e->hp <= 0) {
                snprintf(gs->last_event, sizeof(gs->last_event), "Монстр убит! +10 золота.");
                e->is_alive = 0; m->grid[e->y][e->x] = EMPTY; p->gold += 10;
                gs->monsters_killed++;
                p->stats.monsters_killed++;
            } else if (p->hp <= 0) {
                snprintf(gs->last_event, sizeof(gs->last_event), "Вас убили..."); gs->is_running = 0;
            }
        }
        update_monsters(gs);
        return;
    }

    if (m->biome == BIOME_SWAMP) p->stamina -= 2;
    else p->stamina--;
    
    m->grid[p->y][p->x] = gs->cell_under;
    gs->cell_under = m->grid[new_y][new_x];
    
    p->y = new_y; p->x = new_x;
    p->stats.steps_taken++;
    
    if (p->stamina <= 0) { snprintf(gs->last_event, sizeof(gs->last_event), "Вы устали. Эвакуация..."); gs->is_running = 0; return; }
    m->grid[p->y][p->x] = PLAYER_SYM;

    if (gs->cell_under == 'P') {
        int reward = BASE_GOLD_MULTIPLIER * m->depth;
        if (m->biome == BIOME_CAVE) reward *= 3;
        p->gold += reward;
        snprintf(gs->last_event, sizeof(gs->last_event), "Переход! Награда: %d золота.", reward);
        (*(gs->current_hour))++;
        
        int next_depth = m->depth + 1;
        if (next_depth > p->stats.max_depth) p->stats.max_depth = next_depth;
        
        if (m != NULL) free_map(&m);
        
        m = create_map(next_depth); 
        p->y = 0; p->x = 0;
        generate_map(m, p);
        gs->m = m;
        
        gs->boss_alive = (m->depth % 3 == 0) ? 1 : 0;
        gs->cell_under = EMPTY;
        gs->edge_crosses = 0; gs->portal_active = 0;
        update_monsters(gs);
        return;
    }

    if (crossed) {
        gs->edge_crosses++;
        snprintf(gs->last_event, sizeof(gs->last_event), "Край пересечен (закольцовано)! %d/3", gs->edge_crosses);
        if (gs->edge_crosses >= 3 && !gs->portal_active) {
            gs->portal_active = 1;
            snprintf(gs->last_event, sizeof(gs->last_event), "Появился портал (P)!");
            int p_placed = 0;
            while (!p_placed) {
                int ty = rand() % m->height, tx = rand() % m->width;
                if (m->grid[ty][tx] == EMPTY && !(ty == p->y && tx == p->x)) { 
                    m->grid[ty][tx] = PORTAL; 
                    p_placed = 1; 
                }
            }
        }
    }
    update_monsters(gs);
}

void adventure_mode(Player **p_ptr, int *current_day, int *current_hour, char item_names[][MAX_NAME_LEN]) {
    Player *p = *p_ptr;
    if (p == NULL || p->stamina <= 0) { printf("Нельзя идти в приключение!\n"); return; }

    time_t floor_start_time = time(NULL);

    GameState gs;
    gs.m = create_map(1);
    gs.p = p;
    gs.current_day = current_day;
    gs.current_hour = current_hour;
    gs.boss_alive = (gs.m->depth % 3 == 0) ? 1 : 0;
    strcpy(gs.last_event, "Вы вошли в лес.");
    gs.cell_under = EMPTY; 
    gs.edge_crosses = 0;
    gs.portal_active = 0;
    gs.res_collected = 0;
    gs.monsters_killed = 0;
    gs.is_running = 1;
    
    for(int i=0; i<MAX_ITEMS; i++) strcpy(gs.item_names[i], item_names[i]);

    generate_map(gs.m, p);

    while (gs.is_running) {
        if (*current_hour >= 2 && *current_hour < 8) {
            printf("\n[ЭВАКУАЦИЯ] Наступило 02:00 ночи! Герой падает без сил...\n");
            p->gold /= 2;
            break;
        }
        render_game(&gs);
        char action = process_input();
        update_game(&gs, action);
    }

    time_t floor_end_time = time(NULL);
    double elapsed = difftime(floor_end_time, floor_start_time);
    if ((int)elapsed > 0 && (int)elapsed < p->stats.min_floor_time) {
        p->stats.min_floor_time = (int)elapsed;
    }

    if (p->stamina <= 0) { p->gold /= 2; }
    
    char diary_text[512];
    snprintf(diary_text, sizeof(diary_text), 
             "Поход завершен. День: %d, Этаж: %d. Собрано ресурсов: %d. Убито монстров: %d.\n", 
             *current_day, gs.m->depth, gs.res_collected, gs.monsters_killed);
             
    write_diary_to_file("diary.txt", diary_text);
    printf("\n[ДНЕВНИК] %s", diary_text);
    
    if (gs.m != NULL) free_map(&gs.m);
}