#ifndef COREUTILS_LS_STR_ARRAY_H
#define COREUTILS_LS_STR_ARRAY_H

#include <stddef.h>

// Dynamic array of strings.
typedef struct StrArray_ {
    size_t size;
    size_t capacity;
    const char **arr;
} StrArray;

// Allocate a dynamic array of strings with initial capacity.
StrArray *str_array_alloc(int capacity);

// Free a dynamic array of strings pointed to by str_arr.
void str_array_free(StrArray *str_arr);

// Insert a new string given by str at the end of the array str_arr.
// The str_arr array does not own the given string thus str must not be left dangling
// as long as the array exists.
int str_array_push(StrArray *str_arr, const char *str);

// Sort the given array of strings lexicographically.
void str_array_lexicographic_sort(StrArray *str_arr);

#endif // COREUTILS_LS_STR_ARRAY_H
