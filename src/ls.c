#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <dirent.h>
#include <assert.h>
#include <stdbool.h>

typedef struct str_array_ {
    size_t size;
    size_t capacity;
    const char **arr;
} str_array;

str_array *str_array_alloc(int capacity) {
    assert(capacity > 0);

    str_array *str_arr = malloc(sizeof(str_array));
    if (str_arr == NULL) {
        return NULL;
    }

    str_arr->size = 0;
    str_arr->capacity = capacity;
    str_arr->arr = malloc(sizeof(*str_arr->arr) * capacity);

    if (str_arr->arr == NULL) {
        free(str_arr);
        return NULL;
    }

    return str_arr;
}

void str_array_free(str_array *str_arr) {
    if (str_arr) {
        free(str_arr->arr);
    }
    free(str_arr);
}

int str_array_push(str_array *str_arr, const char *str) {
    assert(str_arr);
    assert(str);

    if (str_arr->size == str_arr->capacity) {
        const char **new_mem = realloc(str_arr->arr, sizeof(*str_arr->arr) * str_arr->capacity * 2);
        if (new_mem == NULL) {
            return 1;
        }
        str_arr->arr = new_mem;
        str_arr->capacity *= 2;
    }

    str_arr->arr[str_arr->size] = str;
    str_arr->size++;

    return 0;
}

int compare_str(const void *lhs, const void *rhs) {
    const char **lhs_str = (const char **) lhs;
    const char **rhs_str = (const char **) rhs;
    return strcmp(*lhs_str, *rhs_str);
}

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

    qsort(file_name_arr->arr, file_name_arr->size, sizeof(*file_name_arr->arr), compare_str);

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
