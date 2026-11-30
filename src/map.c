#include "map.h"
#include <time.h>

Map* create_map(int depth) {
    Map *m = (Map*)malloc(sizeof(Map));
    m->depth = depth;
    m->height = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    m->width = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    
    m->grid = (char**)malloc(m->height * sizeof(char*));
    for (int i = 0; i < m->height; i++) {
        m->grid[i] = (char*)malloc(m->width * sizeof(char));
        for(int j=0; j<m->width; j++) m->grid[i][j] = EMPTY;
    }
    
    // Выделяем память под сущности
    int max_ents = (m->width * m->height * ENTITY_DENSITY) / 100;
    m->entities = (Entity*)malloc(max_ents * sizeof(Entity));
    m->entity_count = 0;
    
    return m;
}

void free_map(Map **m) {
    if (m != NULL && *m != NULL) {
        for (int i = 0; i < (*m)->height; i++) free((*m)->grid[i]);
        free((*m)->grid);
        free_entities(&(*m)->entities, (*m)->entity_count); // Очистка сущностей
        printf("Память карты по адресу %p освобождена\n", (void*)*m);
        free(*m);
        *m = NULL;
    }
}

void generate_map(Map *m, Player *p) {
    // 1. Спавн сущностей
    int max_objs = (m->height * m->width * ENTITY_DENSITY) / 100;
    for (int i = 0; i < max_objs; i++) {
        int tx = rand() % m->width;
        int ty = rand() % m->height;
        if (m->grid[ty][tx] == EMPTY) {
            int r = rand() % 100;
            EntityType type = (r < 60) ? ENT_TREE : (r < 90) ? ENT_ROCK : (r < 95) ? ENT_HEAL : ENT_MONSTER;
            m->entities[m->entity_count] = create_entity(type, tx, ty, m->depth);
            m->entities[m->entity_count].x = tx; 
            m->entities[m->entity_count].y = ty;
            m->grid[ty][tx] = m->entities[m->entity_count].symbol;
            m->entity_count++;
        }
    }

    // 2. БОСС И РЕШЕТКА (6-й вариант)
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

    // 3. Спавн игрока
    int h_placed = 0;
    while (!h_placed) {
        int ty = rand() % m->height, tx = rand() % m->width;
        if (m->grid[ty][tx] == EMPTY) { 
            p->y = ty; p->x = tx; h_placed = 1; 
        }
    }
    m->grid[p->y][p->x] = PLAYER_SYM;
}

void adventure_mode(Player **p_ptr, int *current_day, int *current_hour, char item_names[][MAX_NAME_LEN]) {
    Player *p = *p_ptr;
    if (p == NULL || p->stamina <= 0) { printf("Нельзя идти в приключение!\n"); return; }

    Map *m = create_map(1);
    generate_map(m, p);
    char action;
    int boss_alive = (m->depth % 3 == 0) ? 1 : 0;
    char last_event[256] = "Вы вошли в лес.";

    while (1) {
        // --- 3. RENDER ---
        // (очистка экрана в терминале)
        #ifdef _WIN32
            system("cls");
        #else
            system("clear");
        #endif

        printf("=== Лес (Этаж: %d) ===\n", m->depth);
        if (boss_alive) printf("[!] БОСС ЖИВ! Решетка (X) блокирует портал (P).\n");
        printf("HP: %d/%d | Силы: %d/%d | Золото: %d\n", p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold);
        
        for (int i = 0; i < m->height; i++) {
            for (int j = 0; j < m->width; j++) {
                if (i == p->y && j == p->x) printf("%c", PLAYER_SYM);
                else printf("%c", m->grid[i][j]);
            }
            printf("\n");
        }
        printf("Последнее событие: %s\n", last_event); // ВАЖНОЕ ТРЕБОВАНИЕ
        printf("Ход (W/A/S/D, Q-выход): ");
        
        // --- 1. INPUT ---
        scanf(" %c", &action);
        clear_input_buffer();
        if (action == 'q' || action == 'Q') {
            snprintf(last_event, sizeof(last_event), "Вы вышли из леса.");
            break;
        }

        int new_y = p->y, new_x = p->x;
        if (action == 'w' || action == 'W') new_y--;
        else if (action == 's' || action == 'S') new_y++;
        else if (action == 'a' || action == 'A') new_x--;
        else if (action == 'd' || action == 'D') new_x++;
        else continue;

        // --- 2. UPDATE ---
        if (new_y < 0 || new_y >= m->height || new_x < 0 || new_x >= m->width) {
            new_y = (new_y % m->height + m->height) % m->height;
            new_x = (new_x % m->width + m->width) % m->width;
        }

        if (m->grid[new_y][new_x] == 'X') {
            snprintf(last_event, sizeof(last_event), "Путь заблокирован решеткой! Убейте Босса.");
            continue;
        }

        int entity_idx = -1;
        for (int i = 0; i < m->entity_count; i++) {
            if (m->entities[i].is_alive && m->entities[i].x == new_x && m->entities[i].y == new_y) {
                entity_idx = i; break;
            }
        }

        if (entity_idx != -1) {
            Entity *e = &m->entities[entity_idx];
            
            if (e->type == ENT_BOSS) {
                int dmg_to_boss = p->attack;
                int dmg_to_player = e->attack - (p->defense / 2);
                if (dmg_to_player < 1) dmg_to_player = 1;
                
                e->hp -= dmg_to_boss;
                p->hp -= dmg_to_player;
                snprintf(last_event, sizeof(last_event), "Бой с Боссом! Вы нанесли %d, получили %d.", dmg_to_boss, dmg_to_player);
                
                if (e->hp <= 0) {
                    snprintf(last_event, sizeof(last_event), "БОСС ПОВЕРЖЕН! Решетка снята, +%d золота.", 100 * m->depth);
                    e->is_alive = 0;
                    m->grid[e->y][e->x] = EMPTY;
                    p->gold += 100 * m->depth;
                    boss_alive = 0;
                    for(int i=0; i<m->height; i++)
                        for(int j=0; j<m->width; j++)
                            if(m->grid[i][j] == 'X') m->grid[i][j] = EMPTY;
                    
                    for(int i=0; i<10; i++) if(p->inventory[i] == 0) { p->inventory[i] = e->drop_item_id; break; }
                } else if (p->hp <= 0) {
                    snprintf(last_event, sizeof(last_event), "Вас убили... Эвакуация.");
                    free_map(&m); return;
                }
            } 
            else if (e->type == ENT_TREE || e->type == ENT_ROCK) {
                e->hp -= p->attack;
                p->stamina -= 2;
                snprintf(last_event, sizeof(last_event), "Вы ударили ресурс на %d.", p->attack);
                
                if (e->hp <= 0) {
                    int added = 0;
                    for(int i=0; i<10; i++) { 
                        if(p->inventory[i] == 0) { 
                            p->inventory[i] = e->drop_item_id; 
                            added = 1;
                            break; 
                        } 
                    }
                    if (added) snprintf(last_event, sizeof(last_event), "Ресурс разрушен! Получено: %s", item_names[e->drop_item_id]);
                    else snprintf(last_event, sizeof(last_event), "Ресурс разрушен, но рюкзак полон!");
                    
                    e->is_alive = 0;
                    m->grid[e->y][e->x] = EMPTY;
                }
            }
            else if (e->type == ENT_HEAL) {
                p->hp += 20; if (p->hp > p->max_hp) p->hp = p->max_hp;
                snprintf(last_event, sizeof(last_event), "Аптечка! +20 HP.");
                e->is_alive = 0; m->grid[e->y][e->x] = EMPTY;
            }
            else if (e->type == ENT_MONSTER) {
                int dmg_to_monster = p->attack;
                int dmg_to_player = e->attack - (p->defense / 2);
                if (dmg_to_player < 1) dmg_to_player = 1;
                
                e->hp -= dmg_to_monster;
                p->hp -= dmg_to_player;
                snprintf(last_event, sizeof(last_event), "Бой с монстром! Вы нанесли %d, получили %d.", dmg_to_monster, dmg_to_player);
                
                if (e->hp <= 0) {
                    snprintf(last_event, sizeof(last_event), "Монстр убит! +10 золота.");
                    e->is_alive = 0; m->grid[e->y][e->x] = EMPTY;
                    p->gold += 10;
                } else if (p->hp <= 0) {
                    snprintf(last_event, sizeof(last_event), "Вас убили... Эвакуация.");
                    free_map(&m); return;
                }
            }
            continue;
        }

        // Шаг по пустой клетке
        p->stamina--;
        p->y = new_y; p->x = new_x;
        if (p->stamina <= 0) { 
            snprintf(last_event, sizeof(last_event), "Вы устали. Эвакуация...");
            free_map(&m); return; 
        }
        m->grid[p->y][p->x] = PLAYER_SYM;

        if (m->grid[p->y][p->x] == 'P') {
            snprintf(last_event, sizeof(last_event), "Переход на новый этаж!");
            (*current_hour)++;
            free_map(&m);
            m = create_map(m->depth + 1);
            generate_map(m, p);
            boss_alive = (m->depth % 3 == 0) ? 1 : 0;
        }
    }

    // --- 3. ЖУРНАЛ ---
    if (p->stamina <= 0) { p->gold /= 2; }
    char diary_text[512];
    snprintf(diary_text, sizeof(diary_text), "Поход завершен. Этаж: %d.\n", m->depth);
    write_diary_to_file("diary.txt", diary_text);
    printf("\n[ДНЕВНИК] %s", diary_text);

    free_map(&m);
}