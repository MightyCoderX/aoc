#include <complex.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "utils/common.h"
#include "utils/hashmap.h"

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
