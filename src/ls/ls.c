#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <dirent.h>
#include <stdbool.h>

#include "str_array.h"
#include "opt_parser.h"

// Checks whether a string is a dot ref ('.' or '..') under
// the assumption that it has at least one non-null character
// and it begins with a dot.
static bool is_dot_ref(const char *str) {
    size_t size = strlen(str);
    if (size > 2) {
        return false;
    }

    if (size == 2) {
        return str[1] == '.';
    }

    if (size == 1) {
        return true;
    }

    return false;
}

int main(int argc, char **argv) {
    CmdArgsParseResult parse_result = parse_cmd_args(argc, argv);
    if (!parse_result.parse_succeeded) {
        if (parse_result.err_msg) {
            fprintf(stderr, "%s\n", parse_result.err_msg);
            parse_cmd_free_result(&parse_result);
        } else {
            fprintf(stderr, "%s\n", "Error: unknown error occurred");
        }
        return EXIT_FAILURE;
    }
    OptConf conf = parse_result.conf;
    // not strictly necessary, but good contract to make sure to logically free the result
    parse_cmd_free_result(&parse_result);

    StrArray *file_name_arr = str_array_alloc(1);
    if (file_name_arr == NULL) {
        fprintf(stderr, "Error creating an array of strings: out of memory\n");
        return EXIT_FAILURE;
    }

    DIR *dir_stream = opendir(".");
    if (dir_stream == NULL) {
        fprintf(stderr, "Error opening a directory stream\n");
        str_array_free(file_name_arr);
        return EXIT_FAILURE;
    }

    struct dirent *entry;
    while ((entry = readdir(dir_stream)) != NULL) {
        if (entry->d_name[0] == '.') {
            if (conf.hfd == HIDDEN_FILES_IGNORE_ALL) {
                continue;
            }
            if (conf.hfd == HIDDEN_FILES_IGNORE_DOT_REFS) {
                if (is_dot_ref(entry->d_name)) {
                    continue;
                }
            }
        }

        str_array_push(file_name_arr, entry->d_name);
    }

    str_array_lexicographic_sort(file_name_arr);

    for (int i = 0; i < file_name_arr->size; i++) {
        printf("%s  ", file_name_arr->arr[i]);
    }

    printf("%c", '\n');

    if (closedir(dir_stream)) {
        fprintf(stderr, "Error closing the directory stream\n");
        str_array_free(file_name_arr);
        return EXIT_FAILURE;
    }

    str_array_free(file_name_arr);
    return EXIT_SUCCESS;;
}
