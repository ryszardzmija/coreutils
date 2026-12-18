#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <dirent.h>
#include <stdbool.h>

#include "str_array.h"

// TODO: Change the behavior without arguments to exclude files starting with '.'.
// TODO: Add -a option with the same behavior as the one specifies for ls by the standard.
// TODO: Make sure to think hard about pointers and their lifetime.
int main(int argc, char **argv) {
    bool show_hidden = false;

    if (argc > 1) {
        if (strcmp(argv[1], "-a") == 0) {
            show_hidden = true;
        }
    }

    str_array *file_name_arr = str_array_alloc(1);
    if (file_name_arr == NULL) {
        fprintf(stderr, "Error creating an array of strings: out of memory\n");
        return EXIT_FAILURE;
    }

    DIR *dir_stream = opendir(".");
    if (dir_stream == NULL) {
        fprintf(stderr, "Error opening a directory stream\n");
        return EXIT_FAILURE;
    }

    struct dirent *entry;
    while ((entry = readdir(dir_stream)) != NULL) {
        if (!show_hidden && entry->d_name[0] == '.') {
            continue;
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
        return EXIT_FAILURE;
    }

    return 0;
}
