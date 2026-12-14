#ifndef _COMMON_H
#define _COMMON_H

#include "dynamic_array.h"
#include "hashmap.h"
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define eprintf(fmt, ...) fprintf(stderr, fmt, ##__VA_ARGS__)
#define eprintln(fmt, ...) eprintf(fmt "\n", ##__VA_ARGS__)
#define PANIC(fmt, ...)                                                      \
    do {                                                                     \
        eprintln("PANIC: %s():%d: " fmt, __func__, __LINE__, ##__VA_ARGS__); \
        abort();                                                             \
    } while(0)

#ifndef RELEASE
#define DEBUG_PRINT(fmt, ...) eprintln(fmt, ##__VA_ARGS__)
#else
#define DEBUG_PRINT(fmt, ...)
#endif

#define arrlen(arr) (sizeof(arr) / sizeof(arr[0]))

typedef enum {
    ABS,
    REL,
    BTW,
} LocationType;

typedef struct {
    int x;
    int y;
} Vec2i;

#define vec2i(x, y) \
    (Vec2i) {       \
        x, y        \
    }

#define vec2i_addi(v, x1, y1) vec2i((v).x + (x1), (v).y + (y1))
#define vec2i_add(v1, v2) vec2i((v1).x + (v2).x, (v1).y + (v2).y)
#define vec2i_div(v, d) vec2i((v).x / (d), (v).y / (d))
#define vec2i_print(v) eprintf("(%d, %d)", (v).x, (v).y)
#define vec2i_eq(v1, v2) ((v1).x == (v2).x && (v1).y == (v2).y)

typedef struct {
    char* origin;
    int dx;
    int dy;
} RelativeLocation;

typedef struct {
    char* a;
    char* b;
} BetweenLocation;

typedef struct {
    char* name;
    LocationType type;
    union {
        Vec2i abs;
        RelativeLocation rel;
        BetweenLocation btw;
    } as;
} Location;

Location* loc_new() {
    Location* loc = malloc(sizeof(*loc));
    memset(loc, 0, sizeof(*loc));
    return loc;
}

void loc_free_type_fields(Location* loc) {
    switch(loc->type) {
    case ABS:
        break;
    case REL:
        da_free(loc->as.rel.origin);
        break;
    case BTW:
        free(loc->as.btw.a);
        free(loc->as.btw.b);
        break;
    }
}

void loc_free(Location* loc) {
    assert(loc != NULL);
    da_free(loc->name);
    loc_free_type_fields(loc);
    free(loc);
}

void skipc(FILE* file, int n) {
    for(int i = 0; i < n; i++) {
        getc(file);
    }
}

#endif // _COMMON_H
