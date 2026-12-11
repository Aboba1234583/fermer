#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "utils.h"
#include "player.h"
#include "map.h"
#include "save.h"

int main(int argc, char *argv[]) {
    srand(time(NULL));
    char item_names[10][MAX_NAME_LEN];
    load_item_names("items.txt", item_names);
    time_t session_start_time = time(NULL);

    Player *player = NULL;
    int current_day = 1, current_hour = 8;
    char save_filename[64] = "save.txt";

    if (argc > 1) {
        if (strcmp(argv[1], "--restore") == 0) {
            printf("[СИСТЕМА] Восстановление из бэкапа...\n");
            FILE *src = fopen("save.bak", "r");
            FILE *dst = fopen("save.txt", "w");
            if (src && dst) {
                char ch;
                while ((ch = fgetc(src)) != EOF) fputc(ch, dst);
                fclose(src); fclose(dst);
                printf("[СИСТЕМА] Восстановлено!\n");
            } else {
                printf("[ОШИБКА] Бэкап не найден!\n");
            }
        } else {
            strncpy(save_filename, argv[1], sizeof(save_filename) - 1);
            printf("[СИСТЕМА] Попытка автозагрузки из %s...\n", save_filename);
            player = load_game(&current_day, &current_hour, save_filename);
        }
    }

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
        printf("[S] Сохранить игру\n");
        printf("[L] Загрузить игру\n");
        printf("[P] Показать статистику\n");

        char input[10];
        get_string_input("Ваш выбор: ", input, sizeof(input));

        int choice = -1;
        if (strcasecmp(input, "S") == 0) choice = 100;
        else if (strcasecmp(input, "L") == 0) choice = 101;
        else if (strcasecmp(input, "P") == 0) choice = 102;
        else choice = atoi(input);

        switch (choice) {
            case 0:
            if (player != NULL) {
                    time_t session_end_time = time(NULL);
                    player->stats.total_play_time += (long)difftime(session_end_time, session_start_time);
                }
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
                        int hours = get_int_input("Сколько часов ждать? ", 1, 1000);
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
                        
                        if (player != NULL) {
                            save_game(player, current_day, current_hour, "autosave.txt");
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
                else { 
                    char d[MAX_BUFFER]; 
                    snprintf(d, sizeof(d), "День: %d, Время: %02d:00, Золото: %d\n", current_day, current_hour, player->gold); 
                    write_diary_to_file("diary.txt", d); 
                }
                break;
                
            case 9: 
                printf("Проверка рецептов (заглушка).\n"); 
                break;
            
            case 10: 
                adventure_mode(&player, &current_day, &current_hour, item_names); 
                if (player != NULL) save_game(player, current_day, current_hour, "autosave.txt");
                break;

            case 100:
                if (player == NULL) printf("Сначала создайте игрока!\n");
                else save_game(player, current_day, current_hour, save_filename);
                break;
                
            case 101:
                if (player != NULL) {
                    printf("Удаляем текущего персонажа перед загрузкой...\n");
                    free_player(&player);
                }
                player = load_game(&current_day, &current_hour, save_filename);
                break;
                
            case 102:
                print_statistics(player);
                break;
                
            default:
                printf("Неверный пункт меню!\n");
        }
    }
    return 0;
}