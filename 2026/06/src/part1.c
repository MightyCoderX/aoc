#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "dynamic_array.h"
#include "graph.h"
#include "hashmap.h"
#include "queue.h"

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

void qnode_val_free(QNode* n) {
    (void)n;
    // do nothing, it's a static string not in heap
}

void hmap_entry_print(HMapEntry* entry) {
    GNode* value = entry->value;
    eprintln("%d: %d", entry->key, value->id);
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

    DEBUG_PRINT("Parsing file");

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
    DEBUG_PRINT("Parsing done");

    graph_print(&g);

    GNode** corners = da_new(corners);
    GNode** inners = da_new(inners);

    for(size_t i = 0; i < da_len(g.nodes.keys); i++) {
        GNode* n = hmap_get(&g.nodes, g.nodes.keys[i]);
        if(n->adj_count == 2) {
            eprintln("found corner %d", n->id);
            da_append(corners, n);
        } else if(n->adj_count == 4) {
            // eprintln("found inner %d", n->id);
            da_append(inners, n);
        }
    }

    eprintln("Found corners (count: %zu) and inners (count: %zu), looking for center",
        da_len(corners), da_len(inners));
    GNode* center = NULL;
    for(size_t i = 0; i < da_len(inners); i++) {
        GNode* in = inners[i];
        eprintln("Checking inner node %d ", in->id);
        int prev_dist = -1;
        for(size_t j = 0; j < da_len(corners); j++) {
            GNode* cn = corners[j];
            int dist = graph_get_distance(&g, in->id, cn->id);
            if(prev_dist > -1 && dist != prev_dist) {
                prev_dist = -1;
                break;
            }
            prev_dist = dist;
        }
        if(prev_dist > -1) {
            center = in;
            break;
        }
    }

    da_free(corners);
    da_free(inners);

    printf("%d\n", center->id);

    graph_free(&g);

    fclose(input_file);
    return 0;
}
