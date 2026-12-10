#ifndef _QUEUE_H_
#define _QUEUE_H_

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

#include "common.h"

typedef struct QNode QNode;

struct QNode {
    void* val;
    size_t val_size;
    QNode* next;
};
QNode* qnode_new(void* val, size_t val_size);
void qnode_val_free(QNode* n); // to be defined by user
void qnode_free(QNode** qn);

typedef struct {
    size_t length;
    QNode* head;
    QNode* tail;
} Queue;
Queue* queue_new();
void queue_enqueue(Queue* q, void* val, size_t val_size); // append after tail
bool queue_is_empty(Queue* q);
QNode* queue_dequeue(Queue* q); // remove from head
void queue_print(Queue* q);
void queue_free(Queue** q);

/* Implementation */

QNode* qnode_new(void* val, size_t val_size) {
    QNode* n = malloc(sizeof(*n));

    n->val = val;
    n->val_size = val_size;
    n->next = NULL;

    return n;
}

void qnode_free(QNode** qn) {
    qnode_val_free(*qn);
    free(*qn);
}

Queue* queue_new() {
    Queue* q = malloc(sizeof(*q));
    q->length = 0;
    q->head = NULL;
    q->tail = NULL;

    return q;
}

bool queue_is_empty(Queue* q) {
    return q->head == q->tail && q->head == NULL;
}

void queue_enqueue(Queue* q, void* val, size_t val_size) {
    assert(q != NULL);

    QNode* new_node = qnode_new(val, val_size);
    new_node->next = NULL;

    if(queue_is_empty(q)) {
        q->head = new_node;
        q->tail = new_node;
    } else {
        q->tail->next = new_node;
        q->tail = new_node;
    }

    q->length++;
}

QNode* queue_dequeue(Queue* q) {
    assert(q != NULL);

    QNode* old_head = q->head;
    q->head = q->head->next;

    if(q->head == NULL) {
        q->tail = NULL;
    }

    q->length--;

    return old_head;
}

void queue_print(Queue* q) {
    assert(q != NULL);
    eprintf("(%zu) ", q->length);
    QNode* curr = q->head;
    while(curr != NULL) {
        eprintf("%p->", curr->val);
        curr = curr->next;
    }
    eprintln("NULL");
}

void queue_free(Queue** p_q) {
    assert(p_q != NULL);
    Queue* q = *p_q;
    assert(q != NULL);

    QNode* curr = q->head;
    QNode* next = NULL;
    while(curr != NULL) {
        next = curr->next;
        qnode_free(&curr);
        curr = next;
    }
    free(q);
    *p_q = NULL;
}
#endif // _QUEUE_H_
