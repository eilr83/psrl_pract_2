#ifndef SIMPLE_SED_H
#define SIMPLE_SED_H

#include <stdio.h>
#include <regex.h>

char **parsing_argument_for_regular_verb(const char *command);
int rewriting_original_file(FILE *temp, const char *name_file);
int process_line_replace(regex_t *regex, const char *line, size_t line_len, const char *new_string, FILE *temp);
int replacement(const char *old_string, const char *new_string, FILE *text, char *name_file);
int delete_strings(const char *to_be_deleted, const char *flag, FILE *text, const char *name_file);
int choose_command_to_edit_text(char **arg, FILE *text, char *name_file);

#endif
