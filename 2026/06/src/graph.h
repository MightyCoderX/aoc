#ifndef _GRAPH_H_
#define _GRAPH_H_

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "hashmap.h"
#include "queue.h"

typedef struct {
    int id;
    int* adj_ids;
    size_t adj_count;
    size_t adj_capacity;
} GNode;
GNode* gnode_new(int id);
void gnode_add_adj_id(GNode* n, int id);
bool gnode_has_adj_id(GNode* n, int id);
void gnode_free(GNode** n);

typedef struct {
    HMap nodes;
} Graph;

Graph graph_new();
GNode* graph_add_node(Graph* g, int id);
void graph_add_edge(Graph* g, int id_a, int id_b);

bool graph_has_node(Graph* g, int id);
bool graph_has_edge(Graph* g, int id_a, int id_b);

int graph_get_distance(Graph* g, int id_src, int id_dst);

void graph_print(const Graph* g);
void graph_free(Graph* g);

/* Implementations */

GNode* gnode_new(int id) {
    GNode* n = malloc(sizeof(*n));
    n->id = id;
    n->adj_capacity = 128;
    n->adj_count = 0;
    n->adj_ids = NULL;

    n->adj_ids = calloc(n->adj_capacity, sizeof(*n->adj_ids));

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

void gnode_free(GNode** n) {
    free((*n)->adj_ids);
    (*n)->adj_ids = NULL;
    free(*n);
    *n = NULL;
}

Graph graph_new() {
    Graph g = { 0 };
    hmap_init(&g.nodes, 128);

    return g;
}

GNode* graph_add_node(Graph* g, int id) {
    assert(g != NULL);
    GNode* ex = hmap_get(&g->nodes, id);
    if(ex) return ex;

    GNode* new_node = gnode_new(id);
    hmap_set(&g->nodes, id, new_node);

    return new_node;
}

bool graph_has_edge(Graph* g, int id_a, int id_b) {
    assert(g != NULL);
    GNode* a = hmap_get(&g->nodes, id_a);
    if(!a) return false;

    for(size_t i = 0; i < a->adj_count; i++) {
        GNode* candidate = hmap_get(&g->nodes, a->adj_ids[i]);
        if(candidate->id == id_b) return true;
    }
    return false;
}

void graph_add_edge(Graph* g, int id_a, int id_b) {
    assert(g != NULL);
    GNode* a = hmap_get(&g->nodes, id_a);
    GNode* b = hmap_get(&g->nodes, id_b);

    if(!a) a = graph_add_node(g, id_a);
    if(!b) b = graph_add_node(g, id_b);

    gnode_add_adj_id(a, id_b);
    gnode_add_adj_id(b, id_a);
}

int graph_get_distance(Graph* g, int id_src, int id_dst) {
    GNode* src = hmap_get(&g->nodes, id_src);

    Queue* q = queue_new();
    queue_enqueue(q, src);

    HMap dist;
    hmap_init(&dist, 128);

    hmap_set(&dist, id_src, (void*)0);

    int dst_to_src_dist = -1;
    while(!queue_is_empty(q)) {
        QNode* qn = queue_dequeue(q);
        GNode* u = qn->val;
        qnode_free(&qn);
        int u_dist = (int)(size_t)hmap_get(&dist, u->id);

        if(u->id == id_dst) {
            dst_to_src_dist = u_dist;
            break;
        }

        for(size_t i = 0; i < u->adj_count; i++) {
            int v_id = u->adj_ids[i];
            if(!hmap_has(&dist, v_id)) {
                hmap_set(&dist, v_id, (void*)(size_t)(u_dist + 1));
                queue_enqueue(q, hmap_get(&g->nodes, v_id));
            }
        }
    }

    hmap_free(&dist);
    queue_free(&q);

    return dst_to_src_dist;
}

void graph_print(const Graph* g) {
    for(size_t i = 0; i < g->nodes.count; i++) {
        GNode* n = hmap_get((HMap*)&g->nodes, g->nodes.keys[i]);
        assert(n != NULL);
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
    for(size_t i = 0; i < g->nodes.count; i++) {
        GNode* n = hmap_get((HMap*)&g->nodes, g->nodes.keys[i]);
        gnode_free(&n);
    }
    hmap_free(&g->nodes);
}

#endif // _GRAPH_H_
