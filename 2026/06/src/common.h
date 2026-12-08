#ifndef _COMMON_H
#define _COMMON_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define eprintln(fmt, ...) fprintf(stderr, fmt "\n", ##__VA_ARGS__)
#ifndef RELEASE
#define DEBUG_PRINT(fmt, ...) eprintln(fmt, ##__VA_ARGS__)
#else
#define DEBUG_PRINT(fmt, ...)
#endif

#define foreach(type, el, arr, nmemb) for(type* el = arr; el <= &arr[nmemb - 1]; el++)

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
void graph_add_node(Graph* g, int id);
void graph_add_edge(Graph* g, int id_a, int id_b);

bool graph_has_node(Graph* g, int id);
bool graph_has_edge(Graph* g, int id_a, int id_b);

GNode* graph_get_node_by_id(Graph* g, int id);
GNode* graph_get_center(Graph* g);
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
    foreach(int, o_id, n->adj_ids, n->adj_count) {
        if(*o_id == id) return true;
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
        .node_capacity = 100,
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
    foreach(GNode, n, g->nodes, g->node_count) {
        if(n->id == id) return true;
    }

    return false;
}

void graph_add_node(Graph* g, int id) {
    assert(g != NULL);
    if(graph_has_node(g, id)) return;

    if(g->node_count >= g->node_capacity) {
        graph_nodes_extend(g, 1);
    }

    g->nodes[g->node_count++] = gnode_new(id);
}

GNode* graph_get_node_by_id(Graph* g, int id) {
    assert(g != NULL);
    foreach(GNode, n, g->nodes, g->node_count) {
        if(n->id == id) {
            return n;
        }
    }

    return NULL;
}
bool graph_has_edge(Graph* g, int id_a, int id_b) {
    assert(g != NULL);
    GNode* a = graph_get_node_by_id(g, id_a);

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

    if(a) gnode_add_adj_id(a, id_b);
    if(b) gnode_add_adj_id(b, id_a);
}

GNode* graph_get_center(Graph* g) {
    assert(g != NULL);
    GNode* center = &g->nodes[0];
    size_t max_adjs = center->adj_capacity;
    foreach(GNode, n, g->nodes, g->node_count) {
        if(n->adj_count > max_adjs) {
            max_adjs = n->adj_count;
            center = n;
        }
    }
    return center;
}

void graph_free(Graph* g) {
    foreach(GNode, n, g->nodes, g->node_count) {
        gnode_free(n);
    }
    free(g->nodes);
    g->nodes = NULL;
}

#endif // _COMMON_H
