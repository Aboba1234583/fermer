#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "utils.h"
#include "player.h"
#include "map.h"

int main(void) {
    srand(time(NULL));
    char item_names[10][MAX_NAME_LEN];
    load_item_names("items.txt", item_names);
    
    Player *player = NULL;
    int current_day = 1, current_hour = 8, choice;

    while (1) {
        printf("\n=== Меню ===\n");
        if (player != NULL) printf("Игрок: %s | Золото: %d | Силы: %d\n", player->name, player->gold, player->stamina);
        printf("[0] Выход\n");
        printf("[1] Создать/Пересоздать персонажа\n");
        printf("[2] Карточка персонажа\n");
        printf("[3] Управление временем\n");
        printf("[4] Посмотреть инвентарь\n");
        printf("[5] Положить предмет в слот\n");
        printf("[6] Очистить инвентарь по ID\n");
        printf("[7] Поиск предмета\n");
        printf("[8] Записать дневник\n");
        printf("[9] Проверка рецептов\n");
        printf("[10] Отправиться в приключение\n");

        choice = get_int_input("Ваш выбор: ", 0, 10);

        switch (choice) {
            case 0: 
                free_player(&player); 
                printf("Выход.\n"); 
                return 0;
                
            case 1:
                if (player != NULL) {
                    char confirm[MAX_NAME_LEN];
                    get_string_input("Игрок есть. Удалить? (y/n): ", confirm, sizeof(confirm));
                    if (confirm[0] == 'y' || confirm[0] == 'Y') { free_player(&player); player = create_player(); }
                } else {
                    player = create_player();
                }
                break;
                
            case 2: 
                print_player_stats(player, current_day, current_hour, item_names);
                break;
                
            case 3: {
                int time_choice;
                while (1) {
                    printf("\n--- Управление временем ---\n");
                    printf("[1] Посмотреть на часы\n");
                    printf("[2] Пропустить время (Ждать)\n");
                    printf("[3] Отдохнуть (Лечь спать)\n");
                    printf("[0] Назад в главное меню\n");
                    time_choice = get_int_input("Ваш выбор: ", 0, 3);

                    if (time_choice == 0) break;

                    if (time_choice == 1) {
                        print_clock(current_day, current_hour);
                    } 
                    else if (time_choice == 2) {
                        int hours = get_int_input("Сколько часов ждать? ", 1, 100);
                        int temp_hour = current_hour;
                        int temp_day = current_day;
                        int crosses_night = 0;

                        for (int i = 0; i < hours; i++) {
                            temp_hour++;
                            if (temp_hour >= 24) {
                                temp_hour = 0;
                                temp_day++;
                            }
                            if (temp_hour >= 2 && temp_hour < 8) {
                                crosses_night = 1;
                                break;
                            }
                        }

                        if (crosses_night) {
                            printf("Нельзя проматывать через ночь (02:00 - 08:00)!\n");
                        } else {
                            current_hour = temp_hour;
                            current_day = temp_day;
                            printf("Прошло %d часов.\n", hours);
                        }
                    } 
                    else if (time_choice == 3) {
                        current_day++; 
                        current_hour = 8;
                        if (player != NULL) { 
                            player->hp = player->max_hp; 
                            player->stamina = player->max_stamina; 
                            printf("Вы отдохнули. HP и силы восстановлены.\n"); 
                        } else {
                            printf("Вы отдохнули.\n");
                        }
                    }
                }
                break;
            }
                
            case 4:
                if (player == NULL) printf("Сначала создайте игрока!\n");
                else print_inventory(player->inventory, item_names, INVENTORY_SIZE);
                break;

            case 5: {
                if (player == NULL) { printf("Сначала создайте игрока!\n"); break; }
                int index = get_int_input("Индекс слота (0-9): ", 0, INVENTORY_SIZE - 1);
                int id = get_int_input("ID предмета (0-9): ", 0, 9);
                put_item_in_slot(player->inventory, INVENTORY_SIZE, index, id);
                printf("Предмет '%s' положен в слот %d.\n", item_names[id], index);
                break;
            }

            case 6: {
                if (player == NULL) { printf("Сначала создайте игрока!\n"); break; }
                int id = get_int_input("ID предмета для очистки (0-9): ", 0, 9);
                int removed = remove_items_by_id(player->inventory, INVENTORY_SIZE, id);
                printf("Очищено слотов: %d\n", removed);
                break;
            }
                
            case 7: 
                if (player == NULL) printf("Сначала создайте игрока!\n");
                else { char s[MAX_NAME_LEN]; get_string_input("Название: ", s, sizeof(s)); printf("Поиск выполнен.\n"); }
                break;
                
            case 8:
                if (player == NULL) printf("Сначала создайте игрока!\n");
                else { char d[MAX_BUFFER]; snprintf(d, sizeof(d), "День: %d, Время: %02d:00, Золото: %d\n", current_day, current_hour, player->gold); write_diary_to_file("diary.txt", d); }
                break;
                
            case 9: printf("Проверка рецептов (заглушка).\n"); break;
            
            case 10: 
                adventure_mode(&player, &current_day, &current_hour, item_names); 
                break;
        }
    }
    return 0;
}