#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "graph.h"

#define atoi(str) strtol(str, NULL, 10)

typedef enum {
    NODE_ID,
    ADJ_LIST,
} State;

int pop_int(char* buf, size_t* len) {
    buf[*len] = '\0';
    *len = 0;

    return atoi(buf);
}

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    Graph g = graph_new();

    char c;
    char node_id[32];
    size_t id_len = 0;
    GNode* node = NULL;
    State s = NODE_ID;

    bool stop = false;

    while(!stop && (c = getc(input_file)) != EOF) {
        char ac;
        switch(s) {
        case NODE_ID:
            if(c == '-') {
                int id = pop_int(node_id, &id_len);
                node = graph_add_node(&g, id);

                s = ADJ_LIST;
                break;
            }
            node_id[id_len++] = c;
            break;
        case ADJ_LIST:
            if(c == '\n') {
                PANIC("wtf? why newline after dash");
                s = NODE_ID;
                node = NULL;
                break;
            }

            node_id[id_len++] = c;
            while((ac = getc(input_file)) != '\n') {
                if(ac == ',' || ac == EOF) {
                    int adj_id = pop_int(node_id, &id_len);
                    graph_add_edge(&g, node->id, adj_id);
                    if(ac == EOF) {
                        stop = true;
                        break;
                    }
                } else {
                    node_id[id_len++] = ac;
                }
            }
            int adj_id = pop_int(node_id, &id_len);
            graph_add_edge(&g, node->id, adj_id);
            s = NODE_ID;

            break;
        }
    }

    graph_print(&g);

    GNode* center = graph_get_center(&g);
    printf("%d\n", center->id);

    graph_free(&g);

    fclose(input_file);
    return 0;
}
