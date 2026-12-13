#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "utils/common.h"
#include "utils/hashmap.h"
#include "utils/locmap.h"

void resolve_locations(HMap* name_to_loc, LMap* pos_to_loc) {
    assert(da_len(name_to_loc->keys) == name_to_loc->count);
    bool stop = false;
    while(!stop) {
        stop = true;
        for(size_t i = 0; i < da_len(name_to_loc->keys); i++) {
            Location* l = hmap_get(name_to_loc, name_to_loc->keys[i]);
            assert(l != NULL);

            if(l->type == REL) {
                RelativeLocation* rl = &l->as.rel;
                Location* o = hmap_get(name_to_loc, rl->origin);
                if(o == NULL) {
                    hmap_del(name_to_loc, l->name);
                    continue;
                }
                if(o->type != ABS) continue;
                loc_free_type_fields(l);
                l->type = ABS;
                l->as.abs = vec2i_addi(o->as.abs, rl->dx, rl->dy);
                stop = false;
            } else if(l->type == BTW) {
                BetweenLocation* rl = &l->as.btw;
                Location* a = hmap_get(name_to_loc, rl->a);
                Location* b = hmap_get(name_to_loc, rl->a);
                if(a == NULL || b == NULL) {
                    hmap_del(name_to_loc, l->name);
                    continue;
                }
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

    for(size_t i = 0; i < da_len(name_to_loc->keys); i++) {
        Location* l = hmap_get(name_to_loc, name_to_loc->keys[i]);
        assert(l != NULL && l->type == ABS);
        Vec2i* pos = &l->as.abs;
        lmap_set(pos_to_loc, pos, l);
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

    int max_tot_len = 0;
    for(size_t i = 0; i < pos_to_loc->count; i++) {
        Vec2i* pos = pos_to_loc->keys[i];
        if(!lmap_has(pos_to_loc, pos)) continue;

        eprintln("checking if pos (%d, %d) is center of big X", pos->x, pos->y);

        Vec2i off1 = vec2i_addi(*pos, 1, 1);
        int seg1_len = 0;
        while(off1.x < pos_max.x && off1.y < pos_max.y) {
            if(lmap_has(pos_to_loc, &off1)) seg1_len++;
            off1 = vec2i_addi(off1, 1, 1);
        }
        if(seg1_len == 0) continue;

        Vec2i off2 = vec2i_addi(*pos, -1, 1);
        int seg2_len = 0;
        while(off2.x > pos_min.x && off2.y < pos_max.y) {
            if(lmap_has(pos_to_loc, &off2)) seg2_len++;
            off2 = vec2i_addi(off2, -1, 1);
        }
        if(seg2_len == 0) continue;

        Vec2i off3 = vec2i_addi(*pos, -1, -1);
        int seg3_len = 0;
        while(off3.x > pos_min.x && off3.y > pos_min.y) {
            if(lmap_has(pos_to_loc, &off3)) seg3_len++;
            off3 = vec2i_addi(off3, -1, -1);
        }
        if(seg3_len == 0) continue;

        Vec2i off4 = vec2i_addi(*pos, 1, -1);
        int seg4_len = 0;
        while(off4.x < pos_max.x && off4.y > pos_min.y) {
            if(lmap_has(pos_to_loc, &off4)) seg4_len++;
            off4 = vec2i_addi(off4, 1, -1);
        }
        if(seg4_len == 0) continue;

        int tot_len = seg1_len + seg2_len + seg3_len + seg4_len;

        if(seg1_len == seg2_len && seg2_len == seg3_len && seg3_len == seg4_len) {
            eprintf("found full X at");
            vec2i_print(*pos);
            eprintln(" with size %d", tot_len);
        }

        if(vec2i_eq(off1, off2) && vec2i_eq(off2, off3) && vec2i_eq(off3, off4)) {
            eprintf("found segmented X at");
            vec2i_print(*pos);
            x_pos = *pos;
            eprintln(" with size %d", tot_len);
        }

        if(tot_len > max_tot_len) {
            max_tot_len = tot_len;
            x_pos = *pos;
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
    Location* l = lmap_get(&pos_to_loc, &pos);
    printf("(%s) %d,%d\n", l ? l->name : "NULL", pos.x, pos.y);

    hmap_free(&name_to_loc);
    lmap_free(&pos_to_loc);
    fclose(input_file);
    return 0;
}
