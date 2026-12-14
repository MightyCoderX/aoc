#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils/common.h"
#include "utils/dynamic_array.h"
#include "utils/hashmap.h"

void hmap_entry_print(HMap* map, HMapEntry* entry, size_t index) {
    if(index == 0) {
        eprintln("{");
    }
    Location** locs = entry->value;
    eprintf("    %s: [ ", entry->key);
    for(size_t i = 0; i < da_len(locs); i++) {
        Location* loc = locs[i];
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

        if(i < da_len(locs) - 1) {
            eprintf(", ");
        }
    }
    eprintf(" ]");
    if(index == map->count - 1) {
        eprintln("\n}");
    } else {
        eprintln(",");
    }
}

#define da_clear(arr)         \
    arr[0] = '\0';            \
    da_header(arr)->count = 0

void parse_file(FILE* file, HMap* name_to_locs) {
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
                if(!hmap_has(name_to_locs, loc->name)) {
                    hmap_set(name_to_locs, loc->name, NULL);
                }
                Location** locs = (Location**)hmap_get(name_to_locs, loc->name);
                da_append(locs, loc);
                hmap_set(name_to_locs, loc->name, locs);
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

void resolve_locations(HMap* name_to_locs) {
    assert(da_len(name_to_locs->keys) == name_to_locs->count);
    bool stop = false;
    while(!stop) {
        stop = true;
        for(size_t i = 0; i < da_len(name_to_locs->keys); i++) {
            Location** locs = hmap_get(name_to_locs, name_to_locs->keys[i]);
            for(size_t j = 0; j < da_len(locs); j++) {
                Location* l = locs[j];
                assert(l != NULL);

                if(l->type == REL) {
                    RelativeLocation* rl = &l->as.rel;
                    Location** origin_locs = hmap_get(name_to_locs, rl->origin);
                    if(origin_locs == NULL) {
                        continue;
                    }
                    for(size_t k = 0; k < da_len(origin_locs); k++) {
                        Location* o = origin_locs[k];
                        if(o->type != ABS) continue;
                        loc_free_type_fields(l);
                        l->type = ABS;
                        l->as.abs = vec2i_addi(o->as.abs, rl->dx, rl->dy);
                        stop = false;
                    }
                } else if(l->type == BTW) {
                    BetweenLocation* rl = &l->as.btw;
                    Location** a_locs = hmap_get(name_to_locs, rl->a);
                    Location** b_locs = hmap_get(name_to_locs, rl->b);
                    if(a_locs == NULL || b_locs == NULL) continue;

                    for(size_t k = 0; k < da_len(a_locs); k++) {
                        Location* a = a_locs[k];
                        if(a == NULL) continue;
                        for(size_t m = 0; m < da_len(b_locs); m++) {
                            Location* b = b_locs[m];
                            if(b == NULL) continue;
                            if(a->type != ABS || b->type != ABS) continue;

                            Vec2i al_a = a->as.abs;
                            Vec2i al_b = b->as.abs;
                            Vec2i m = vec2i_div(vec2i_add(al_a, al_b), 2);
                            loc_free_type_fields(l);
                            l->type = ABS;
                            l->as.abs = m;
                            stop = false;
                        }
                    }
                }
            }
        }
    }
}

void get_path_for_loc_name(HMap* name_to_locs, char* loc_name) {
    assert(name_to_locs != NULL);
    Location** locs = hmap_get(name_to_locs, loc_name);
    if(locs == NULL) {
        // TODO: get all locs from entries that have locname in one of
        // the locations in the value array to get all possible info

        return;
    }

    for(size_t i = 0; i < da_len(locs); i++) {
        Location* loc = locs[i];
        switch(loc->type) {
        case ABS: {
            Vec2i abs = loc->as.abs;
            eprintln("got abs coords: %s is at %d,%d", loc->name, abs.x, abs.y);
            return;
        }
        case REL: {
            RelativeLocation* rl = &loc->as.rel;
            eprintln("got relative coords: %s is (%d,%d) from %s", loc->name, rl->dx, rl->dy,
                rl->origin);
            get_path_for_loc_name(name_to_locs, rl->origin);
            return;
        }
        case BTW: {
            BetweenLocation* bl = &loc->as.btw;
            eprintln("got between coords: %s is between %s and %s", loc->name, bl->a, bl->b);
            get_path_for_loc_name(name_to_locs, bl->a);
            get_path_for_loc_name(name_to_locs, bl->b);

            return;
        }
        }
    }
}

Vec2i get_x_pos(HMap* name_to_locs) {
    get_path_for_loc_name(name_to_locs, "X");

    return vec2i(0, 0);
}

void locs_free(Location** locs) {
    for(size_t i = 0; i < da_len(locs); i++) {
        loc_free(locs[i]);
    }
    da_free(locs);
}

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    HMap name_to_locs;
    hmap_init(&name_to_locs, 128);
    name_to_locs.value_free_func = (hmap_free_value_t)locs_free;

    parse_file(input_file, &name_to_locs);
    // hmap_print(&name_to_locs);
    eprintln("hmap len = %zu", name_to_locs.count);

    resolve_locations(&name_to_locs);
    hmap_print(&name_to_locs);

    Vec2i pos = get_x_pos(&name_to_locs);
    printf("%d,%d\n", pos.x, pos.y);

    hmap_free(&name_to_locs);
    fclose(input_file);
    return 0;
}
