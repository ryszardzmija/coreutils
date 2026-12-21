#include "str_array.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define FAST_CAP_GROWTH_LIMIT 10000

static int compare_str(const void *lhs, const void *rhs) {
    const char **lhs_str = (const char **) lhs;
    const char **rhs_str = (const char **) rhs;
    return strcmp(*lhs_str, *rhs_str);
}

static int grow_capacity(StrArray *str_arr) {
    assert(str_arr);

    const float growth_factor = str_arr->capacity < FAST_CAP_GROWTH_LIMIT ? 2.0f : 1.25f;
    const size_t mul_cap = str_arr->capacity == 0 ? 1 : str_arr->capacity;
    const size_t new_cap = (size_t) ((float) mul_cap * growth_factor);
    char **new_arr = realloc(str_arr->arr, new_cap * sizeof(*str_arr->arr));
    if (new_arr == NULL) {
        return -1;
    }

    str_arr->arr = new_arr;
    str_arr->capacity = new_cap;
    return 0;
}

static int push_element(StrArray *str_arr, char *str) {
    assert(str_arr);
    assert(str);

    if (str_arr->size == str_arr->capacity) {
        if (grow_capacity(str_arr)) {
            return -1;
        }
    }

    str_arr->arr[str_arr->size] = str;
    str_arr->size++;
    return 0;
}

StrArray *str_array_alloc(size_t capacity) {
    StrArray *str_arr = malloc(sizeof(StrArray));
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

void str_array_free(StrArray *str_arr) {
    if (str_arr) {
        for (int i = 0; i < str_arr->size; i++) {
            free(str_arr->arr[i]);
        }
        free(str_arr->arr);
        free(str_arr);
    }
}

int str_array_reserve(StrArray *str_arr, size_t capacity) {
    assert(str_arr);

    if (capacity <= str_arr->size) {
        return 0;
    }

    char **new_arr = realloc(str_arr->arr, capacity * sizeof(*str_arr->arr));
    if (new_arr == NULL) {
        return -1;
    }

    str_arr->arr = new_arr;
    str_arr->capacity = capacity;
    return 0;
}

int str_array_push_owned(StrArray *str_arr, char *str) {
    return push_element(str_arr, str);
}

int str_array_push_copy(StrArray *str_arr, const char *str) {
    assert(str);

    char *str_copy = malloc(strlen(str) + 1);
    if (str_copy == NULL) {
        return -1;
    }

    strcpy(str_copy, str);
    return push_element(str_arr, str_copy);
}

void str_array_lexicographic_sort(const StrArray *str_arr) {
    assert(str_arr);
    qsort(str_arr->arr, str_arr->size, sizeof(*str_arr->arr), compare_str);
}
