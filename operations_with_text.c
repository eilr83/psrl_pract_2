#include <stdio.h>
#include <regex.h>
#include <stdlib.h>
#include <string.h>
#include "simple_sed.h"

// функция перезаписывает исходный файл, данными которые были во временном файле
int rewriting_original_file(FILE *temp, const char *name_file) {
    
    if (fflush(temp) != 0) { // Пробуем очстить буфер и испраивить ошибки, если были
        fprintf(stderr, "Ошибка сброса буфера временного файла\n");
        return 1;
    }
    
    rewind(temp); // курсор в начало
    
    FILE *out = fopen(name_file, "w"); // перезаписываем
    
    if (out == NULL) {
        fprintf(stderr,"Не удалось открыть исходный файл для записи!\n");
        return 1;
    }

    char buffer_to_copy[4096]; // копируем блоками по 4 кб
    size_t bytes;
    
    while ((bytes = fread(buffer_to_copy, 1, sizeof(buffer_to_copy), temp)) > 0) {
        if (fwrite(buffer_to_copy, 1, bytes, out) != bytes) {
            fprintf(stderr, "Не удалось записать данные в исходный файл!\n");
            fclose(out);
            return 1;
        }
    }
    
    if (ferror(temp)) { // если 0, то конец файла, если не ноль, значит была ошибка
        fprintf(stderr, "Ошибка чтения из временного файла!\n");
        fclose(out);
        return 1;
    }
    
    // fwrite буферезирована, сбрасывается при закрытии файла
    if (fclose(out) != 0) { // проверка на потерю данных
        fprintf(stderr, "Ошибка закрытия выходного файла!\n");
        return 1;
    }
    
    return 0;
}

// Замена всех вхождений в одной строке
int process_line_replace(regex_t *regex, const char *line, size_t line_len, const char *new_string, FILE *temp) {
    size_t pos = 0;
    int error_flags = 0;
    regmatch_t match; // структура для хранения нач. и кон. индексов совпадения
    char error_buffer_for_regex[256];

    while (pos <= line_len) {
        // ищем первое совпадение в ост. строке, начиная с pos
        int result_regexec = regexec(regex, line + pos, 1, &match, error_flags);
        
        if (result_regexec == REG_NOMATCH) { // Ничего не нашлось
            fwrite(line + pos, 1, line_len - pos, temp); // дописываем отсаток как есть
            break;
        }
        
        if (result_regexec != 0) { // произошла ошибка
            regerror(result_regexec, regex, error_buffer_for_regex, sizeof(error_buffer_for_regex));
            fprintf(stderr, "Ошибка выполнения regex: %s\n", error_buffer_for_regex);
            return 1;
        }

        // записываем текст до совпадения и строчку замены
        fwrite(line + pos, 1, (size_t)match.rm_so, temp);
        fputs(new_string, temp);

        size_t match_len = (size_t)(match.rm_eo - match.rm_so);
        pos += (size_t)match.rm_eo; // сдвигаем курсор чуть дальше конца найд. значения
        error_flags = REG_NOTBOL;  // запрещаем '^' срабывать второй раз "Xa" а не "XX"

        // если пустое совпадение
        if (match_len == 0) {
            if (pos < line_len) {
                fputc(line[pos], temp); // копируем 1 символ и идем дальше
                pos++;
            } 
            else {
                break; // Достигли конца строки
            }
        } 
        else if (pos < line_len) {
            // Если после непустого совпадения сразу идёт пустое совпадение в той же позиции — пропускаем его
            regmatch_t next_match;
            int next_result_regexec = regexec(regex, line + pos, 1, &next_match, REG_NOTBOL);
            if (next_result_regexec == 0 && next_match.rm_so == 0 && next_match.rm_eo == 0) {
                fputc(line[pos], temp);
                pos++;
            }
        }
    }

    return 0;
}


// замена текста по регулярному выражению regex
int replacement(const char *old_string, const char *new_string, FILE *text, char *name_file) {
    if (text == NULL) {
        fprintf(stderr,"Не удалось открыть файл!\n");
        return 1;
    }
    
    if (old_string == NULL || old_string[0] == '\0') {
        fprintf(stderr, "Пустой шаблон поиска при замене!\n");
        fclose(text);
        return 1;
    } 

    char errbuf_for_regex[256];
    regex_t regex; // структура для скомпилированного выражения regex
    
    int reg_comp = regcomp(&regex, old_string, REG_EXTENDED);
    
    // ошибка при некорректном шаблоне регулярки
    if (reg_comp != 0) {
        regerror(reg_comp, &regex, errbuf_for_regex, sizeof(errbuf_for_regex));
        fprintf(stderr, "Ошибка при компиляции regex %s!\n", errbuf_for_regex);
        fclose(text);
        return 1;
    }

    FILE *temp = tmpfile(); // создание временного файла
    
    if (temp == NULL) {
        fprintf(stderr,"Не удалось создать временный файл!\n");
        regfree(&regex);
        fclose(text);
        return 1;
    }

    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    
    // читаем файл построчно
    while ((read = getline(&line, &len, text)) != -1) { // -1 если конец файла
        int new_line = 0;
        
        // срезаем \n чтобы $ в регулярке означал конец текста строки
        if (read > 0 && line[read - 1] == '\n') {
            line[read - 1] = '\0'; // искуственно создаем конец строки
            new_line = 1; // запоминаем перенос
            read--;
        }
        
        if (process_line_replace(&regex, line, read, new_string, temp) != 0) {
            free(line);
            fclose(text);
            regfree(&regex);
            fclose(temp);
            return 1;
        }

        if (new_line) {
            fputc('\n', temp);
        }
    }  

    int read_err = ferror(text);
    // очистка
    free(line);
    fclose(text);
    regfree(&regex);
    
    if (read_err) {
        fprintf(stderr, "Ошибка чтения исходного файла!\n");
        fclose(temp);
        return 1;
    }

    int status_error_with_file = rewriting_original_file(temp, name_file);
    fclose(temp); // удаляем временный файл
    return status_error_with_file;
}

int delete_strings(const char *to_be_deleted, const char *flag, FILE *text, const char *name_file) {
    if (flag == NULL || strcmp(flag, "d") != 0) {
        fprintf(stderr, "Некорректный флаг для удаления!\n");
        
        if (text) {
            fclose(text);
        }
        
        return 1;
    }

    if (text == NULL) {
        fprintf(stderr, "Не удалось открыть файл!\n");
        return 1;
    }

    if (to_be_deleted == NULL || to_be_deleted[0] == '\0') {
        fprintf(stderr, "Пустой шаблон для удаления в строчке!\n");
        fclose(text);
        return 1;
    }

    regex_t regex;
    char error_buffer_for_regex[256];
    int result_regcomp = regcomp(&regex, to_be_deleted, REG_EXTENDED);
    if (result_regcomp != 0) {
        regerror(result_regcomp, &regex, error_buffer_for_regex, sizeof(error_buffer_for_regex));
        fprintf(stderr, "Ошибка компиляции regex %s!\n", error_buffer_for_regex);
        fclose(text);
        return 1;
    }

    FILE *temp = tmpfile();
    if (temp == NULL) {
        fprintf(stderr, "Не удалось создать временный файл!\n");
        regfree(&regex);
        fclose(text);
        return 1;
    }

    char *line = NULL;
    size_t len = 0;
    ssize_t read;

    while ((read = getline(&line, &len, text)) != -1) {
        int new_line = 0;
        if (read > 0 && line[read - 1] == '\n') {
            line[read - 1] = '\0';
            read--;
            new_line = 1;
        }

        int result_regexec = regexec(&regex, line, 0, NULL, 0);
        if (result_regexec == REG_NOMATCH) {
            // Сохраняем строки, которые не совпали с шаблоном
            fputs(line, temp);
            if (new_line) {
                fputc('\n', temp);
            }
        } 
        else if (result_regexec != 0) {
            regerror(result_regexec, &regex, error_buffer_for_regex, sizeof(error_buffer_for_regex));
            fprintf(stderr, "Ошибка выполнения regex %s!\n", error_buffer_for_regex);
            free(line);
            fclose(text);
            regfree(&regex);
            fclose(temp);
            return 1;
        }
    }
    
    // очистка
    int read_err = ferror(text);
    free(line);
    fclose(text);
    regfree(&regex);

    if (read_err) {
        fprintf(stderr, "Ошибка чтения исходного файла!\n");
        fclose(temp);
        return 1;
    }

    int status_error_with_file = rewriting_original_file(temp, name_file);
    fclose(temp);
    return status_error_with_file;
}
