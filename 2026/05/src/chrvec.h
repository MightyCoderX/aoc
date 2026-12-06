#ifndef CHRVEC_H_
#define CHRVEC_H_
#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

typedef struct {
    size_t len;
    size_t capacity;
    char* chars;
} ChrVec;

ChrVec chrvec_new(void);
ChrVec chrvec_from_cstr(const char* str);
void chrvec_extend(ChrVec* vec, size_t amount);
ChrVec chrvec_dup(ChrVec* vec);

void chrvec_push(ChrVec* vec, char c);
char chrvec_pop(ChrVec* vec);

void chrvec_cat(ChrVec* vec, const char* str);
bool chrvec_contains(ChrVec* vec, char needle);

char chrvec_get(ChrVec* vec, long idx);
void chrvec_set(ChrVec* vec, char* str);
void chrvec_tr_chr(ChrVec* vec, char c1, char c2);

void chrvec_print(ChrVec* vec);
void chrvec_free(ChrVec* vec);

ChrVec chrvec_new(void) {
    ChrVec vec = {
        .len = 0,
        .capacity = 10,
        .chars = NULL,
    };
    vec.chars = malloc(vec.capacity);
    assert(vec.chars != NULL && "Buy more RAM");
    vec.chars[0] = '\0';

    return vec;
}

ChrVec chrvec_from_cstr(const char* str) {
    size_t len = strlen(str);
    ChrVec vec = {
        .len = len,
        .capacity = (len + 1) * 2,
        .chars = NULL,
    };

    vec.chars = malloc(vec.capacity);
    assert(vec.chars != NULL && "Buy more RAM");
    memcpy(vec.chars, str, len);
    vec.chars[len] = '\0';

    return vec;
}

ChrVec chrvec_dup(ChrVec* vec) {
    return chrvec_from_cstr(vec->chars);
}

void chrvec_extend(ChrVec* vec, size_t amount) {
    vec->capacity += amount;
    vec->capacity = ceil((float)vec->capacity * 1.5);
    vec->chars = realloc(vec->chars, vec->capacity);
    assert(vec->chars != NULL && "Buy more RAM");
}

void chrvec_push(ChrVec* vec, char c) {
    if(!(vec->len < vec->capacity)) {
        eprintln("bad vec %p: len=%zu cap=%zu chars=%p\n", (void*)vec, vec->len, vec->capacity,
            (void*)vec->chars);
        abort();
    }
    if(vec->len + 1 >= vec->capacity) {
        chrvec_extend(vec, 1);
    }

    vec->chars[vec->len++] = c;
    vec->chars[vec->len] = '\0';
}

char chrvec_pop(ChrVec* vec) {
    assert(vec->len < vec->capacity);
    if(vec->len == 0) return '\0';
    char c = vec->chars[--vec->len];
    vec->chars[vec->len] = '\0';
    return c;
}

void chrvec_cat(ChrVec* vec, const char* str) {
    assert(vec->len < vec->capacity);
    int len = strlen(str);
    if(vec->len + len >= vec->capacity) {
        chrvec_extend(vec, len + 1);
    }
    memcpy(vec->chars + vec->len, str, len);
    vec->len += len;
    vec->chars[vec->len] = '\0';
}

#define chrvec_catf(vec, fmt, ...)                                                                 \
    do {                                                                                           \
        size_t len = snprintf(NULL, 0, fmt, ##__VA_ARGS__);                                        \
        if((vec)->len + len + 1 >= (vec)->capacity) {                                              \
            chrvec_extend((vec), len);                                                             \
        }                                                                                          \
        snprintf((vec)->chars + (vec)->len, len + 1, fmt, ##__VA_ARGS__);                          \
        (vec)->len += len;                                                                         \
    } while(0)

bool chrvec_contains(ChrVec* vec, char needle) {
    for(size_t i = 0; i < vec->len; i++) {
        if(vec->chars[i] == needle) {
            return true;
        }
    }
    return false;
}

char chrvec_get(ChrVec* vec, long idx) {
    size_t index = idx;

    if(idx < 0L) {
        index = vec->len + idx;
    }

    if(index >= vec->len) {
        PANIC("index %ld out of bounds [0,%zu]\n", idx, vec->len);
    }

    return vec->chars[index];
}

void chrvec_set(ChrVec* vec, char* str) {
    size_t len = strlen(str);

    if(vec->len + len + 1 >= vec->capacity) {
        chrvec_extend(vec, len);
    }

    memcpy(vec->chars, str, len);
    vec->chars[len] = '\0';
    vec->len = len;
}

#define chrvec_setf(vec, fmt, ...)                                                                 \
    do {                                                                                           \
        size_t len = snprintf(NULL, 0, fmt, ##__VA_ARGS__);                                        \
        if((vec)->len + len + 1 >= (vec)->capacity) {                                              \
            chrvec_extend(vec, len);                                                               \
        }                                                                                          \
        snprintf((vec)->chars, len + 1, fmt, ##__VA_ARGS__);                                       \
        (vec)->len = len;                                                                          \
    } while(0)

void chrvec_tr_chr(ChrVec* vec, char c1, char c2) {
    for(size_t i = 0; i < vec->len; i++) {
        if(vec->chars[i] == c1) {
            vec->chars[i] = c2;
        }
    }
}

void chrvec_print(ChrVec* vec) {
    eprintf("[");
    if(vec->chars) {
        for(size_t i = 0; i < vec->len; i++) {
            printf("'%c'", vec->chars[i]);
            if(i < vec->len - 1) printf(", ");
        }
    }
    printf("]\n");
}

void chrvec_free(ChrVec* vec) {
    vec->len = 0;
    vec->capacity = 0;
    free(vec->chars);
}
#endif // CHRVEC_H_
