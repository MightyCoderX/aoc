#ifndef _COMMON_H
#define _COMMON_H

#include "dynamic_array.h"
#include "hashmap.h"
#include <ctype.h>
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
} InstructionType;

typedef struct {
    int x;
    int y;
} Vec2i;

Vec2i vec2i(int x, int y) {
    return (Vec2i) { x, y };
}

typedef struct {
    char* location;
    InstructionType type;
    union {
        Vec2i abs;
        struct {
            char* origin;
            int dx;
            int dy;
        } rel;
        struct {
            char* a;
            char* b;
        } btw;
    } as;
} Instruction;
Instruction* ins_new() {
    Instruction* ins = malloc(sizeof(*ins));
    memset(ins, 0, sizeof(*ins));
    return ins;
}

void ins_free(Instruction* ins) {
    da_free(ins->location);
    switch(ins->type) {
    case ABS:
        break;
    case REL:
        da_free(ins->as.rel.origin);
        break;
    case BTW:
        free(ins->as.btw.a);
        free(ins->as.btw.b);
        break;
    }
    free(ins);
}

void hmap_entry_print(HMap* map, HMapEntry* entry, size_t index) {
    if(index == 0) {
        eprintln("{");
    }
    Instruction* ins = entry->value;
    eprintf("    %s: ", entry->key);
    switch(ins->type) {
    case ABS:
        eprintf("(%d, %d)", ins->as.abs.x, ins->as.abs.y);
        break;
    case REL:
        eprintf("(%d, %d) from %s", ins->as.rel.dx, ins->as.rel.dy, ins->as.rel.origin);
        break;
    case BTW:
        eprintf("between %s and %s", ins->as.btw.a, ins->as.btw.b);
        break;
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
        INS_NAME,
        IS,
        ABS_COORDS,
        REL_COORDS,
        BTW_COORDS,
        NL,
    } state = INS_NAME;

    Instruction* ins = ins_new();
    da_init(ins->location);

    char* num_str = da_new(num_str);
    char nc;

    char c;
    bool stop = false;
    do {
        c = getc(file);
        eprintln("parsing '%c' (%d), state %d", c, c, state);
        switch(state) {
        case INS_NAME:
            if(isalpha(c)) {
                da_append(ins->location, c);
            } else if(isspace(c)) {
                state = IS;
                da_append(ins->location, '\0');
                hmap_set(map, ins->location, ins);
                eprintln("parsed location name %s", ins->location);
            } else {
                PANIC("expected [A-Za-z ] got '%c'", c);
            }
            break;
        case IS:
            eprintln("is pos: %zu", ftell(file) - 1);
            if(c != 'i') {
                PANIC("expected 'i' got '%c'", c);
            }
            skipc(file, 2); // skip "s "
            c = getc(file);
            eprintln("c after 'is' skip '%c'", c);
            switch(c) {
            case 'a': // "at"
                ins->type = ABS;
                skipc(file, 2); // skip "t "
                state = ABS_COORDS;
                break;
            case '-':
            case '+':
                ins->type = REL;
                da_init(ins->as.rel.origin);
                ungetc(c, file);
                state = REL_COORDS;
                break;
            case 'b':
                ins->type = BTW;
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
                eprintln("got abs x %s", num_str);
                ins->as.abs.x = atoi(num_str);
                da_clear(num_str);
            } else if(c == '\n' || c == EOF) {
                da_append(num_str, '\0');
                eprintln("got abs y %s", num_str);
                ins->as.abs.y = atoi(num_str);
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
                ins->as.rel.dx = atoi(num_str);
                da_clear(num_str);
            } else if(c == ' ') {
                da_append(num_str, '\0');
                ins->as.rel.dy = atoi(num_str);
                da_clear(num_str);

                skipc(file, strlen("from "));

                do {
                    nc = getc(file);

                    if(isalpha(nc)) {
                        da_append(ins->as.rel.origin, nc);
                    } else if(nc == '\n' || nc == EOF) {
                        da_append(ins->as.rel.origin, '\0');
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
                ins->as.btw.a = strdup(num_str);
                da_clear(num_str);
            } else if(c == '\n' || c == EOF) {
                da_append(num_str, '\0');
                ins->as.btw.b = strdup(num_str);
                da_clear(num_str);
                ungetc(c, file);
                state = NL;
            } else {
                PANIC("expected [A-Za-z\\n'EOF' ] got '%c', at %zu", c, ftell(file) - 1);
            }
            break;
        case NL:
            nc = getc(file);
            if(nc == EOF) {
                stop = true;
            } else {
                ungetc(nc, file);
                ins = ins_new();
                state = INS_NAME;
            }
            break;
        }
    } while(!stop);

    da_free(num_str);
}

Vec2i get_coords_for_loc(HMap* map, char* loc) {
    Instruction* ins = hmap_get(map, loc);
    eprintln("getting coords for %s", loc);
    assert(ins != NULL);

    switch(ins->type) {
    case ABS:
        return ins->as.abs;
    case REL: {
        Vec2i c = get_coords_for_loc(map, ins->as.rel.origin);
        return vec2i(c.x + ins->as.rel.dx, c.y + ins->as.rel.dy);
    }
    case BTW: {
        Vec2i a = get_coords_for_loc(map, ins->as.btw.a);
        Vec2i b = get_coords_for_loc(map, ins->as.btw.b);

        int mx = (a.x + b.x) / 2;
        int my = (a.y + b.y) / 2;

        return vec2i(mx, my);
    }
    }

    return vec2i(0, 0);
}

#endif // _COMMON_H
