#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "utils/common.h"
#include "utils/hashmap.h"

void resolve_locations(HMap* name_to_loc) {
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
}

Vec2i get_x_pos(HMap* name_to_loc) {
    return vec2i(0, 0);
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

    resolve_locations(&name_to_loc);
    hmap_print(&name_to_loc);

    Vec2i pos = get_x_pos(&name_to_loc);
    printf("%d,%d\n", pos.x, pos.y);

    hmap_free(&name_to_loc);
    fclose(input_file);
    return 0;
}
