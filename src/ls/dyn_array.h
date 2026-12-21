#ifndef COREUTILS_LS_DYN_ARRAY_H
#define COREUTILS_LS_DYN_ARRAY_H

#include <stddef.h>
#include <assert.h>

// Dynamic array storing elements of homogeneous type.
typedef struct {
    size_t size;
    size_t capacity;
    void *arr;
    size_t elem_size;
    void (*free_cb) (void *);
} DynArray;

// Create a dynamic array with elements of the given size in bytes and
// initial capacity. Size of the elements must be positive. On success
// pointer to the structure representing the dynamic array, on error NULL.
DynArray *dyn_array_alloc(size_t capacity, size_t elem_size);

// Destroy the dynamic array. Note that if elements of the
// array stores handles to resources which must be released
// then it is the caller's responsibility to do so.
void dyn_array_free(DynArray *dyn_arr);

// Reserve the memory for the number of elements given by capacity.
// If the given capacity is smaller than or equal to the current
// size of the dynamic array then this function is a noop. On success
// zero, on error a nonzero integer.
int dyn_array_reserve(DynArray *dyn_arr, size_t capacity);

// Insert an element at the end of the dynamic array and initialize it
// with the value pointed to by p. On success zero, on error a nonzero integer.
int dyn_array_push(DynArray *dyn_arr, const void *p);

// Get a pointer to the element in dyn_arr at index idx.
static inline void *dyn_array_get(const DynArray *dyn_arr, size_t idx) {
    assert(dyn_arr);
    assert(dyn_arr->arr);
    assert(idx < dyn_arr->size);
    return (char *) dyn_arr->arr + idx * dyn_arr->elem_size;
}

// Set a callback which will be called on each element of the dynamic array
// when it is destroyed.
void dyn_array_set_free_callback(DynArray *dyn_arr, void (*free_cb) (void *));

#endif // COREUTILS_LS_DYN_ARRAY_H
