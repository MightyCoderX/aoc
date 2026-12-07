#ifndef INTVEC_H_
#define INTVEC_H_
#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

typedef struct {
    size_t count;
    size_t capacity;
    int* values;
} IntVec;

IntVec intvec_new(void);
void intvec_extend(IntVec* vec);

void intvec_push(IntVec* vec, int value);
int intvec_pop(IntVec* vec);

bool intvec_contains(IntVec* vec, int needle);

int intvec_get(IntVec* vec, long idx);
void intvec_set(IntVec* vec, long idx, int value);

void intvec_print(IntVec* vec);
void intvec_free(IntVec* vec);

IntVec intvec_new(void) {
    IntVec vec = {
        .count = 0,
        .capacity = 10,
        .values = NULL,
    };
    vec.values = calloc(vec.capacity, sizeof(*vec.values));
    assert(vec.values != NULL && "Buy more RAM");

    return vec;
}

void intvec_extend(IntVec* vec) {
    vec->capacity = ceil((float)vec->capacity * 1.5);
    vec->values = reallocarray(vec->values, vec->capacity, sizeof(*vec->values));
    assert(vec->values != NULL && "Buy more RAM");
}

void intvec_push(IntVec* vec, int value) {
    assert(vec->count < vec->capacity);
    if(vec->count + 1 >= vec->capacity) {
        intvec_extend(vec);
    }

    vec->values[vec->count++] = value;
}

int intvec_pop(IntVec* vec) {
    assert(vec->count < vec->capacity);
    assert(vec->count > 0);
    int n = vec->values[--vec->count];
    return n;
}

bool intvec_contains(IntVec* vec, int needle) {
    for(size_t i = 0; i < vec->count; i++) {
        if(vec->values[i] == needle) {
            return true;
        }
    }
    return false;
}

int intvec_get(IntVec* vec, long idx) {
    size_t index = idx;

    if(idx < 0L) {
        index = vec->count + idx;
    }

    if(index >= vec->count) {
        PANIC("index %ld out of bounds [0,%zu]\n", idx, vec->count);
    }

    return vec->values[index];
}

void intvec_set(IntVec* vec, long idx, int value) {
    size_t index = idx;

    if(idx < 0L) {
        index = vec->count + idx;
    }

    if(index >= vec->count) {
        PANIC("index %ld out of bounds [0,%zu]\n", idx, vec->count);
    }

    vec->values[index] = value;
}

void intvec_print(IntVec* vec) {
    eprintf("[");
    if(vec->values) {
        for(size_t i = 0; i < vec->count; i++) {
            eprintf("%d", vec->values[i]);
            if(i < vec->count - 1) eprintf(", ");
        }
    }
    eprintf("]\n");
}

void intvec_free(IntVec* vec) {
    vec->count = 0;
    vec->capacity = 0;
    free(vec->values);
}
#endif // INTVEC_H_
