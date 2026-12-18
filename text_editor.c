#include <stdio.h>
#include <stdlib.h>
#include "simple_sed.h" // Подключаем свой заголовочный файл

int main(int argc, char **argv) {
    
    if (argc != 3) { // Проверка, на корректность количества аргументов
        fprintf(stderr,"Введено неккоректное количество аргументов!\n");
        return 1;
    }
    
    // открываем файл для чтения
    FILE *text = fopen(argv[1], "rt");
    
    if (text == NULL) { // проверка открытия файла
        fprintf(stderr,"Не удалось открыть файл!\n");
        return 1;
    }
    
    char *command  = argv[2]; // Получаем команду
    char **arg = parsing_argument_for_regular_verb(command); // аргументы команды
    
    if (arg == NULL) {
        fprintf(stderr,"Не удалось считать аргументы команды!\n");
        fclose(text);
        return 1;
    }
   
    // выполняем замену или удаление 0 хор. 1 плохо
    int status = choose_command_to_edit_text(arg, text, argv[1]);
    for (int i = 0; i < 3; ++i) { // Очистка памяти
        free(arg[i]);
    }
    
    free(arg);
    arg = NULL;
    
    return status;
}
