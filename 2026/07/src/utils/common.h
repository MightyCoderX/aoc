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

void hmap_entry_print(HMap* map, HMapEntry* entry, size_t index) {
    if(index == 0) {
        eprintln("{");
    }
    Location* loc = entry->value;
    eprintf("    %s: ", entry->key);
    if(loc != NULL) {
        switch(loc->type) {
        case ABS:
            eprintf("(%d, %d)", loc->as.abs.x, loc->as.abs.y);
            break;
        case REL:
            eprintf("(%d, %d) from %s", loc->as.rel.dx, loc->as.rel.dy, loc->as.rel.origin);
            break;
        case BTW:
            eprintf("between %s and %s", loc->as.btw.a, loc->as.btw.b);
            break;
        }
    } else {
        eprintf("NULL");
    }
    if(index == map->count - 1) {
        eprintln("\n}");
    } else {
        eprintln(",");
    }
}

void skipc(FILE* file, int n) {
    for(int i = 0; i < n; i++) {
        getc(file);
    }
}

#define da_clear(arr)         \
    arr[0] = '\0';            \
    da_header(arr)->count = 0

void parse_file(FILE* file, HMap* map) {
    enum {
        LOC_NAME,
        IS,
        ABS_COORDS,
        REL_COORDS,
        BTW_COORDS,
        NL,
    } state = LOC_NAME;

    Location* loc = loc_new();
    da_init(loc->name);

    char* num_str = da_new(num_str);
    char nc;

    char c;
    bool stop = false;
    do {
        c = getc(file);
        switch(state) {
        case LOC_NAME:
            if(isalpha(c)) {
                da_append(loc->name, c);
            } else if(isspace(c)) {
                state = IS;
                da_append(loc->name, '\0');
                hmap_set(map, loc->name, loc);
            } else {
                PANIC("expected [A-Za-z ] got '%c'", c);
            }
            break;
        case IS:
            if(c != 'i') {
                PANIC("expected 'i' got '%c'", c);
            }
            skipc(file, 2); // skip "s "
            c = getc(file);
            switch(c) {
            case 'a': // "at"
                loc->type = ABS;
                skipc(file, 2); // skip "t "
                state = ABS_COORDS;
                break;
            case '-':
            case '+':
                loc->type = REL;
                da_init(loc->as.rel.origin);
                ungetc(c, file);
                state = REL_COORDS;
                break;
            case 'b':
                loc->type = BTW;
                skipc(file, strlen("etween "));
                state = BTW_COORDS;
                break;
            }
            break;
        case ABS_COORDS:
            if(isdigit(c)) {
                da_append(num_str, c);
            } else if(c == ',') {
                da_append(num_str, '\0');
                loc->as.abs.x = atoi(num_str);
                da_clear(num_str);
            } else if(c == '\n' || c == EOF) {
                da_append(num_str, '\0');
                loc->as.abs.y = atoi(num_str);
                da_clear(num_str);
                ungetc(c, file);
                state = NL;
            } else {
                PANIC("expected [0-9\\-+,] got '%c'", c);
            }
            break;
        case REL_COORDS:
            if(isdigit(c) || c == '-' || c == '+') {
                da_append(num_str, c);
            } else if(c == ',') {
                da_append(num_str, '\0');
                loc->as.rel.dx = atoi(num_str);
                da_clear(num_str);
            } else if(c == ' ') {
                da_append(num_str, '\0');
                loc->as.rel.dy = atoi(num_str);
                da_clear(num_str);

                skipc(file, strlen("from "));

                do {
                    nc = getc(file);

                    if(isalpha(nc)) {
                        da_append(loc->as.rel.origin, nc);
                    } else if(nc == '\n' || nc == EOF) {
                        da_append(loc->as.rel.origin, '\0');
                        break;
                    } else {
                        PANIC("expected [A-Za-z] got '%c'", nc);
                    }
                } while(nc != '\n' && nc != EOF);
                ungetc(nc, file);
                state = NL;
            } else {
                PANIC("expected [0-9\\,f] got '%c', at %zu", c, ftell(file) - 1);
            }

            break;
        case BTW_COORDS:
            if(isalpha(c)) {
                da_append(num_str, c);
            } else if(c == ' ') {
                skipc(file, strlen("and "));
                da_append(num_str, '\0');
                loc->as.btw.a = strdup(num_str);
                da_clear(num_str);
            } else if(c == '\n' || c == EOF) {
                da_append(num_str, '\0');
                loc->as.btw.b = strdup(num_str);
                da_clear(num_str);
                ungetc(c, file);
                state = NL;
            } else {
                PANIC("expected [A-Za-z\\n'EOF' ] got '%c', at %zu", c, ftell(file) - 1);
            }
            break;
        case NL:
            nc = getc(file);
            if(c == EOF || nc == EOF) {
                stop = true;
                loc = NULL;
            } else {
                ungetc(nc, file);
                loc = loc_new();
                state = LOC_NAME;
            }
            break;
        }
    } while(!stop);

    da_free(num_str);
}

Vec2i get_coords_for_loc_name(HMap* map, char* loc_name) {
    assert(map != NULL);
    Location* loc = hmap_get(map, loc_name);
    if(loc == NULL) {
        return vec2i(0, 0);
    }

    switch(loc->type) {
    case ABS:
        return loc->as.abs;
    case REL: {
        RelativeLocation* rl = &loc->as.rel;
        Vec2i c = get_coords_for_loc_name(map, rl->origin);
        return vec2i(c.x + rl->dx, c.y + rl->dy);
    }
    case BTW: {
        BetweenLocation* bl = &loc->as.btw;
        Vec2i a = get_coords_for_loc_name(map, bl->a);
        Vec2i b = get_coords_for_loc_name(map, bl->b);

        int mx = (a.x + b.x) / 2;
        int my = (a.y + b.y) / 2;

        return vec2i(mx, my);
    }
    }

    return vec2i(0, 0);
}

#endif // _COMMON_H
