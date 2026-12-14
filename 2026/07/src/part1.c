#include <complex.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "utils/common.h"
#include "utils/hashmap.h"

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

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    HMap map;
    hmap_init(&map, 128);
    map.value_free_func = (hmap_free_value_t)loc_free;

    parse_file(input_file, &map);
    hmap_print(&map);
    eprintln("hmap len = %zu", map.count);

    Vec2i pos = get_coords_for_loc_name(&map, "SHOVEL");
    hmap_free(&map);

    printf("%d,%d\n", pos.x, pos.y);

    fclose(input_file);
    return 0;
}
