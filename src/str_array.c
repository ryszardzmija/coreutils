#include "str_array.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

static int compare_str(const void *lhs, const void *rhs) {
    const char **lhs_str = (const char **) lhs;
    const char **rhs_str = (const char **) rhs;
    return strcmp(*lhs_str, *rhs_str);
}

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

void str_array_lexicographic_sort(str_array *str_arr) {
    if (str_arr) {
        qsort(str_arr->arr, str_arr->size, sizeof(*str_arr->arr), compare_str);
    }
}
