#ifndef COREUTILS_STR_ARRAY_H
#define COREUTILS_STR_ARRAY_H

#include <stddef.h>

// Dynamic array of strings.
typedef struct str_array_ {
    size_t size;
    size_t capacity;
    const char **arr;
} str_array;

// Allocate a dynamic array of strings with initial capacity.
str_array *str_array_alloc(int capacity);

// Free a dynamic array of strings pointed to by str_arr.
void str_array_free(str_array *str_arr);

// Insert a new string given by str at the end of the array str_arr.
// The array does not own the given string thus str must not be left dangling
// as long as the array exists.
int str_array_push(str_array *str_arr, const char *str);

// Sort the given array of strings lexicographically.
void str_array_lexicographic_sort(str_array *str_arr);

#endif // COREUTILS_STR_ARRAY_H
