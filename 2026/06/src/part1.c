#include <stdio.h>

#include "common.h"

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    Graph g = graph_new();
    graph_add_node(&g, 1);
    graph_add_edge(&g, 1, 2);
    graph_add_edge(&g, 1, 3);

    graph_add_node(&g, 2);
    graph_add_edge(&g, 2, 3);

    graph_add_node(&g, 3);

    GNode* center = graph_get_center(&g);
    printf("%d\n", center->id);

    graph_free(&g);

    fclose(input_file);
    return 0;
}
