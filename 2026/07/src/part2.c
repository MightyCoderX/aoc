#include <limits.h>
#include <stddef.h>
#include <stdio.h>

#include "utils/common.h"
#include "utils/hashmap.h"
#include "utils/locmap.h"

void resolve_locations(HMap* name_to_loc, LMap* pos_to_loc) {
    for(size_t i = 0; i < name_to_loc->count; i++) {
        Location* l = hmap_get(name_to_loc, name_to_loc->keys[i]);
        if(l->type != ABS) {
            Vec2i pos = get_coords_for_loc_name(name_to_loc, l->name);
            if(l->type == REL) {
                RelativeLocation* rl = &l->as.rel;
                da_free(rl->origin);
            }
            if(l->type == BTW) {
                BetweenLocation* bl = &l->as.btw;
                free(bl->a);
                free(bl->b);
            }
            l->type = ABS;
            l->as.abs.x = pos.x;
            l->as.abs.y = pos.y;
            lmap_set(pos_to_loc, &l->as.abs, l);
        }
    }
}

void lmap_entry_print(LMap* map, LMapEntry* entry, size_t index) {
    if(index == 0) {
        eprintln("{");
    }
    Location* loc = entry->value;
    eprintf("    (%d, %d): %s", entry->key.x, entry->key.y, loc->name);
    if(index == map->count - 1) {
        eprintln("\n}");
    } else {
        eprintln(",");
    }
}

Vec2i find_giant_x(HMap* name_to_loc, LMap* pos_to_loc) {
    Vec2i pos_min = vec2i(INT_MAX, INT_MAX);
    for(size_t i = 0; i < name_to_loc->count; i++) {
        Location* l = hmap_get(name_to_loc, name_to_loc->keys[i]);
        Vec2i p = l->as.abs;
        if(p.x == -1 || p.y == -1) continue;
        if(p.x < pos_min.x && p.y < pos_min.y) {
            pos_min = p;
        }
    }

    Vec2i pos_max = { 0 };
    for(size_t i = 0; i < name_to_loc->count; i++) {
        Location* l = hmap_get(name_to_loc, name_to_loc->keys[i]);
        Vec2i p = l->as.abs;
        if(p.x == -1 || p.y == -1) continue;
        if(p.x > pos_max.x && p.y > pos_max.y) {
            pos_max = p;
        }
    }

    eprintln("pos_min: %d %d", pos_min.x, pos_min.y);
    eprintln("pos_max: %d %d", pos_max.x, pos_max.y);

    Vec2i x_pos = vec2i(0, 0);

    for(size_t i = 0; i < pos_to_loc->count; i++) {
        Vec2i* pos = pos_to_loc->keys[i];
        if(!lmap_has(pos_to_loc, pos)) continue;

        eprintln("checking if pos (%d, %d) is center of big X", pos->x, pos->y);

        Vec2i off = *pos;
        int seg1_len = 0;
        while(lmap_has(pos_to_loc, &off)) {
            off = vec2i_addi(off, 1, 1);
            seg1_len++;
        }

        off = *pos;
        int seg2_len = 0;
        while(lmap_has(pos_to_loc, &off)) {
            off = vec2i_addi(off, -1, 1);
            seg2_len++;
        }

        off = *pos;
        int seg3_len = 0;
        while(lmap_has(pos_to_loc, &off)) {
            off = vec2i_addi(off, -1, -1);
            seg3_len++;
        }

        off = *pos;
        int seg4_len = 0;
        while(lmap_has(pos_to_loc, &off)) {
            off = vec2i_addi(off, 1, -1);
            seg4_len++;
        }

        if(seg1_len == seg2_len && seg2_len == seg3_len && seg3_len == seg4_len) {
            x_pos = *pos;
            break;
        }
    }

    return x_pos;
}

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    HMap name_to_loc;
    hmap_init(&name_to_loc, 128);
    name_to_loc.value_free_func = (hmap_free_value_t)loc_free;

    parse_file(input_file, &name_to_loc);
    hmap_print(&name_to_loc);
    eprintln("hmap len = %zu", name_to_loc.count);

    LMap pos_to_loc;
    lmap_init(&pos_to_loc, name_to_loc.count);
    resolve_locations(&name_to_loc, &pos_to_loc);
    hmap_print(&name_to_loc);
    lmap_print(&pos_to_loc);

    Vec2i pos = find_giant_x(&name_to_loc, &pos_to_loc);
    printf("(%s) %d,%d\n", lmap_get(&pos_to_loc, &pos)->name, pos.x, pos.y);

    hmap_free(&name_to_loc);
    lmap_free(&pos_to_loc);
    fclose(input_file);
    return 0;
}
