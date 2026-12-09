#ifndef _COMMON_H
#define _COMMON_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define eprintf(fmt, ...) fprintf(stderr, fmt, ##__VA_ARGS__)
#define eprintln(fmt, ...) eprintf(fmt "\n", ##__VA_ARGS__)
#define PANIC(fmt, ...)                                                                            \
    do {                                                                                           \
        eprintln("PANIC: %s():%d: " fmt, __func__, __LINE__, ##__VA_ARGS__);                       \
        abort();                                                                                   \
    } while(0)

#ifndef RELEASE
#define DEBUG_PRINT(fmt, ...) eprintln(fmt, ##__VA_ARGS__)
#else
#define DEBUG_PRINT(fmt, ...)
#endif

#define arrlen(arr) (sizeof(arr) / sizeof(arr[0]))

typedef struct {
    int id;
    int* adj_ids;
    size_t adj_count;
    size_t adj_capacity;
} GNode;
GNode gnode_new(int id);
void gnode_add_adj_id(GNode* n, int id);
bool gnode_has_adj_id(GNode* n, int id);
void gnode_free(GNode* n);

typedef struct {
    GNode* nodes;
    size_t node_count;
    size_t node_capacity;
} Graph;

Graph graph_new();
GNode* graph_add_node(Graph* g, int id);
void graph_add_edge(Graph* g, int id_a, int id_b);

bool graph_has_node(Graph* g, int id);
bool graph_has_edge(Graph* g, int id_a, int id_b);

GNode* graph_get_node_by_id(Graph* g, int id);
GNode* graph_get_center(Graph* g);

void graph_print(const Graph* g);
void graph_free(Graph* g);

/* Implementations */

GNode gnode_new(int id) {
    GNode n = {
        .id = id,
        .adj_capacity = 128,
        .adj_count = 0,
        .adj_ids = NULL,
    };

    n.adj_ids = calloc(n.adj_capacity, sizeof(*n.adj_ids));

    return n;
}

void gnode_add_adj_id(GNode* n, int id) {
    assert(n != NULL);
    if(gnode_has_adj_id(n, id)) return;

    if(n->adj_count >= n->adj_capacity) {
        n->adj_capacity *= 2;
        n->adj_capacity += 1;
    }

    n->adj_ids[n->adj_count++] = id;
}
bool gnode_has_adj_id(GNode* n, int id) {
    assert(n != NULL);
    for(size_t i = 0; i < n->adj_count; i++) {
        if(n->adj_ids[i] == id) return true;
    }
    return false;
}

void gnode_free(GNode* n) {
    free(n->adj_ids);
    n->adj_ids = NULL;
}

Graph graph_new() {
    Graph g = {
        .nodes = NULL,
        .node_capacity = 4096,
        .node_count = 0,
    };

    g.nodes = calloc(g.node_capacity, sizeof(*g.nodes));
    assert(g.nodes != NULL && "Buy more RAM lol");

    return g;
}

void graph_nodes_extend(Graph* g, size_t amount) {
    assert(g != NULL);
    g->node_capacity *= 2;
    g->node_capacity += amount;
    g->nodes = realloc(g->nodes, g->node_capacity * sizeof(*g->nodes));
}

bool graph_has_node(Graph* g, int id) {
    assert(g != NULL);
    for(size_t i = 0; i < g->node_count; i++) {
        GNode* n = &g->nodes[i];
        if(n->id == id) return true;
    }

    return false;
}

GNode* graph_add_node(Graph* g, int id) {
    assert(g != NULL);
    GNode* ex = graph_get_node_by_id(g, id);
    if(ex) return ex;

    if(g->node_count >= g->node_capacity) {
        graph_nodes_extend(g, 1);
    }

    g->nodes[g->node_count++] = gnode_new(id);

    return &g->nodes[g->node_count - 1];
}

GNode* graph_get_node_by_id(Graph* g, int id) {
    assert(g != NULL);
    for(size_t i = 0; i < g->node_count; i++) {
        GNode* n = &g->nodes[i];
        if(n->id == id) {
            return n;
        }
    }

    return NULL;
}
bool graph_has_edge(Graph* g, int id_a, int id_b) {
    assert(g != NULL);
    GNode* a = graph_get_node_by_id(g, id_a);
    if(!a) return false;

    for(size_t i = 0; i < a->adj_count; i++) {
        GNode* candidate = graph_get_node_by_id(g, a->adj_ids[i]);
        if(candidate->id == id_b) return true;
    }
    return false;
}

void graph_add_edge(Graph* g, int id_a, int id_b) {
    assert(g != NULL);
    GNode* a = graph_get_node_by_id(g, id_a);
    GNode* b = graph_get_node_by_id(g, id_b);

    if(!a) a = graph_add_node(g, id_a);
    if(!b) b = graph_add_node(g, id_b);

    gnode_add_adj_id(a, id_b);
    gnode_add_adj_id(b, id_a);
}

GNode* graph_get_center(Graph* g) {
    assert(g != NULL);
    GNode* center = &g->nodes[0];
    size_t max_adjs = center->adj_count;

    for(size_t i = 0; i < g->node_count; i++) {
        GNode* n = &g->nodes[i];
        if(n->adj_count > max_adjs) {
            max_adjs = n->adj_count;
            center = n;
        }
    }
    return center;
}

void graph_print(const Graph* g) {
    for(size_t i = 0; i < g->node_count; i++) {
        GNode* n = &g->nodes[i];
        eprintf("%d-", n->id);
        for(size_t j = 0; j < n->adj_count; j++) {
            eprintf("%d", n->adj_ids[j]);
            if(j < n->adj_count - 1) {
                eprintf(",");
            }
        }
        eprintln();
    }
}

void graph_free(Graph* g) {
    for(size_t i = 0; i < g->node_count; i++) {
        GNode* n = &g->nodes[i];
        gnode_free(n);
    }
    free(g->nodes);
    g->nodes = NULL;
}

#endif // _COMMON_H
