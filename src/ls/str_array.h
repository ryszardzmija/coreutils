#ifndef COREUTILS_LS_STR_ARRAY_H
#define COREUTILS_LS_STR_ARRAY_H

#include <stddef.h>

// Dynamic array of strings.
typedef struct StrArray_ {
    size_t size;
    size_t capacity;
    char **arr;
} StrArray;

// Create an empty dynamic array of strings with a given initial capacity.
// Initial capacity must be a positive integer.
StrArray *str_array_alloc(size_t capacity);

// Free the dynamic array of strings pointed to by pointer str_arr.
// After the referenced memory is freed and any pointers to it are left dangling.
void str_array_free(StrArray *str_arr);

// Reserve memory for the number of elements given by capacity. If the given
// capacity is smaller than the current size of the array this function is a noop.
// On success returns zero, on error returns a non-zero integer.
int str_array_reserve(StrArray *str_arr, size_t capacity);

// Insert the given string str at the end of the given dynamic array.
// Ownership of the given string is transferred to the dynamic array.
// str must point to memory dynamically allocated using malloc().
// On success returns zero, on error returns a non-zero integer.
int str_array_push_owned(StrArray *str_arr, char *str);

// Insert the given string str at the end of the given dynamic array.
// Given string str is copied into the dynamic array, so its ownership
// is not transferred to the dynamic array. On success returns zero,
// on error returns a non-zero integer.
int str_array_push_copy(StrArray *str_arr, const char *str);

// Sort the given array of strings lexicographically.
void str_array_lexicographic_sort(const StrArray *str_arr);

#endif // COREUTILS_LS_STR_ARRAY_H
