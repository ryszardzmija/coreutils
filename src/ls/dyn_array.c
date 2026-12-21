#include "dyn_array.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define FAST_CAP_GROWTH_LIMIT 10000

// TODO: Think how to centralize the logic for growing dynamic arrays. The issue
// TODO: is that this logic operates on structures of different types. Implementing
// TODO: StrArray in terms of DynArray could be possible the issue is that using a
// TODO: more specialized functionality specifically for dynamic arrays owning
// TODO: dynamically allocated strings might be the right way to divide functionality
// TODO: into "specialized" and "generic" dynamic arrays.
static int grow_capacity(DynArray *dyn_arr) {
    assert(dyn_arr);

    const float growth_factor = dyn_arr->capacity < FAST_CAP_GROWTH_LIMIT ? 2.0f : 1.25f;
    const size_t mul_cap = dyn_arr->capacity == 0 ? 1 : dyn_arr->capacity;
    const size_t new_cap = (size_t) ((float) mul_cap * growth_factor);
    void *new_arr = realloc(dyn_arr->arr, new_cap * sizeof(*dyn_arr->arr));
    if (new_arr == NULL) {
        return -1;
    }

    dyn_arr->arr = new_arr;
    dyn_arr->capacity = new_cap;
    return 0;
}

DynArray *dyn_array_alloc(size_t capacity, size_t elem_size) {
    assert(elem_size > 0);

    DynArray *dyn_arr = malloc(sizeof(DynArray));
    if (dyn_arr == NULL) {
        return NULL;
    }

    dyn_arr->arr = malloc(capacity * elem_size);
    if (dyn_arr->arr == NULL) {
        free(dyn_arr);
        return NULL;
    }

    dyn_arr->size = 0;
    dyn_arr->capacity = capacity;
    dyn_arr->elem_size = elem_size;
    dyn_arr->free_cb = NULL;

    return dyn_arr;
}

void dyn_array_free(DynArray *dyn_arr) {
    if (dyn_arr) {
        assert(dyn_arr->arr);

        if (dyn_arr->free_cb) {
            for (int i = 0; i < dyn_arr->size; i++) {
                dyn_arr->free_cb((char *) dyn_arr->arr + i * dyn_arr->elem_size);
            }
        }

        free(dyn_arr->arr);
        free(dyn_arr);
    }
}

int dyn_array_reserve(DynArray *dyn_arr, size_t capacity) {
    assert(dyn_arr);

    if (capacity <= dyn_arr->size) {
        return 0;
    }

    void *new_mem = realloc(dyn_arr->arr, capacity * dyn_arr->elem_size);
    if (new_mem == NULL) {
        return -1;
    }

    dyn_arr->arr = new_mem;
    dyn_arr->capacity = capacity;

    return 0;
}

int dyn_array_push(DynArray *dyn_arr, const void *p) {
    assert(dyn_arr);
    assert(p);
    
    if (dyn_arr->size == dyn_arr->capacity) {
        if (grow_capacity(dyn_arr)) {
            return -1;
        }
    }

    memcpy((char *) dyn_arr->arr + dyn_arr->size * dyn_arr->elem_size, p, dyn_arr->elem_size);
    dyn_arr->size++;

    return 0;
}

void dyn_array_set_free_callback(DynArray *dyn_arr, void (*free_cb) (void *)) {
    assert(dyn_arr);
    dyn_arr->free_cb = free_cb;
}
