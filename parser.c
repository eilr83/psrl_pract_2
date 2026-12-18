#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "simple_sed.h"

// Разбиение комманды на отдельные части, для дальнейшей обработки
char **parsing_argument_for_regular_verb(const char *command) {
   
    if (command == NULL || command[0] == '\0') { // если пустая команда
        fprintf(stderr, "Вы передали пустую строку!\n");
        return NULL;
    }
   
    if (strchr(command, '/') == NULL) { // Если совсем нет слешей
        fprintf(stderr,"Команада неккоретна, у вас нет ни одного /, чтобы применять различные действия к вашему файлу!\n");
        return NULL;
    }
    
    int slash_count = 0;
    const char *temp = strchr(command, '/'); // ищем первый слеш
    
    while (temp != NULL) { // Пока есть слеши, считаем их
        slash_count++;
        temp = strchr(temp + 1, '/');
    }
    
    // для замены s/a/b/ нужно 3 слеша f для удаления /a/d 2
    int expected_slashes;
    if (command[0] == 's') {
        expected_slashes = 3;
    }
    else {
        expected_slashes = 2;
    }
    
    int size = 3;

    if (slash_count < expected_slashes) {
        fprintf(stderr,"Некорректное количество аргументов (мало)!\n");
        return NULL;
    }
    else if (slash_count > expected_slashes) {
        fprintf(stderr,"Передано слишком много аргументов для одной команды!\n");
        return NULL;
    }
    
    char **var = (char **)(calloc(size, sizeof(char *)));
    
    if (var == NULL) {
        fprintf(stderr,"Не удалось выделять память, под аргументы комманды!\n");
        return NULL;
    }

    const char *start = command;
    const char *end = strchr(command, '/');
    
    // пилим команду на 3 части команда, шаблон, замена или флаг d
    for (int i = 0; i < size; ++i) {
        int len = 0;
        
        if (end != NULL) {
            len = end - start;
        } 
        else {
            len = strlen(start);
        }
        
        var[i] = (char *)(calloc(len + 1,sizeof(char)));
        if (var[i] == NULL) {
            fprintf(stderr, "Не удалось выделить память!\n");
            
            for (int j = 0; j < i; ++j) {
                free(var[j]);
            }
            
            free(var);
            var = 0;
            
            return NULL;
        }
        
        strncpy(var[i], start, len);
        var[i][len] = '\0';
        
        if (end != NULL) {
            start = end + 1;
            end = strchr(start, '/');
        }
    }
    
    // проверка, что после последнего слеша в команде s/././ нет лишних символов
    if (command[0] == 's' && start[0] != '\0') {
        fprintf(stderr, "Лишние символы после / в команде s!\n");
        for (int k = 0; k < 3; ++k) free(var[k]);
        free(var);
        return NULL;
    }

    return var;
}

// Выбор пользователя, что он хочет делать с текстом
int choose_command_to_edit_text(char **arg, FILE *text, char *name_file) {
    if (arg[0][0] != 's' && arg[0][0] != '\0') { // проверка, что первый символ s или пустота
        fprintf(stderr,"В первом параметре команды, написана неподдерживаемая команда: %s", arg[0]);
        fclose(text);
        return 1;
    }
    
    if (strcmp(arg[0], "s") == 0) {
        return replacement(arg[1], arg[2], text, name_file);
    }
    else if (strcmp(arg[0], "") == 0 && strcmp(arg[2], "d") == 0) {
        return delete_strings(arg[1], arg[2], text, name_file);
    }
    else {
        fprintf(stderr, "Неизвестная команда!\n");
        fclose(text);
        return 1;
    }
}
