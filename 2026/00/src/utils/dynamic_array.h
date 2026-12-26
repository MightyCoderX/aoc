#ifndef _SHADOW_ARRAY_H_
#define _SHADOW_ARRAY_H_

#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

typedef struct {
    size_t memb_size;
    size_t count;
    size_t capacity;
} ShadowHeader;

void da_free(void* arr);

#define da_header(arr) (((ShadowHeader*)arr) - 1)
#define da_len(arr) da_header(arr)->count
#define da_last(arr) arr[da_len(arr) - 1]
#define da_init(arr) arr = _da_alloc(sizeof(*arr), 128)
#define da_new(arr) _da_alloc(sizeof(*arr), 128)
#define _da_maybe_extend(arr)                                                    \
    da_header(arr)->count >= da_header(arr)->capacity ? _da_extend(arr, 1) : arr
#define da_append(arr, val)                 \
    do {                                    \
        if(arr == NULL) da_init(arr);       \
        arr = _da_maybe_extend(arr);        \
        arr[da_header(arr)->count++] = val; \
    } while(0)

#define da_foreach(type, item, arr) for(type item = arr; item < (arr + da_len(arr)); item++)

#define da_remove_val(arr, val)               \
    for(size_t j = 0; j < da_len(arr); j++) { \
        if(arr[j] == val) da_remove(arr, j);  \
    }

void* _da_alloc(size_t memb_size, size_t initial_capacity) {
    ShadowHeader* hdr = malloc(sizeof(ShadowHeader) + memb_size * initial_capacity);
    hdr->memb_size = memb_size;
    hdr->count = 0;
    hdr->capacity = initial_capacity;

    return hdr + 1;
}

#define da_get(arr, i) ((char*)arr + da_header(arr)->memb_size * (i))

void da_remove(void* arr, size_t index) {
    for(size_t i = index; i < da_len(arr) - 1; i++) {
        *da_get(arr, i) = *da_get(arr, i + 1);
    }
}

void* _da_extend(void* arr, size_t amount) {
    assert(arr != NULL);
    da_header(arr)->capacity += amount;
    da_header(arr)->capacity *= 2;
    ShadowHeader* hdr = realloc(da_header(arr),
        sizeof(ShadowHeader) + da_header(arr)->capacity * da_header(arr)->memb_size);
    return hdr + 1;
}

void da_free(void* arr) {
    assert(arr != NULL);
    free(da_header(arr));
}

#endif // _SHADOW_ARRAY_H_
