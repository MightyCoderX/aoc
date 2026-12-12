#ifndef _HASHMAP_H_
#define _HASHMAP_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "dynamic_array.h"

typedef struct HMapEntry HMapEntry;

struct HMapEntry {
    int key;
    void* value;
    HMapEntry* next;
};
HMapEntry* hmap_entry_new(int key, void* value);
void hmap_entry_print(HMapEntry* entry);
void hmap_entry_free(HMapEntry* entry);

typedef struct {
    int* items;
    size_t count;
    size_t capacity;
} IntList;

typedef struct {
    HMapEntry** buckets;
    size_t nbuckets;
    size_t count;
    int* keys;
} HMap;

void hmap_init(HMap* map, size_t nbuckets);
bool hmap_has(HMap* map, int key);
void hmap_set(HMap* map, int key, void* value);
void* hmap_get(HMap* map, int key);
void hmap_del(HMap* map, int key);
void hmap_foreach(HMap* map, void (*visit)(HMapEntry* entry));
void hmap_print(HMap* map);
void hmap_free(HMap* map);

/* Implementation */

HMapEntry* hmap_entry_new(int key, void* value) {
    HMapEntry* new_entry = malloc(sizeof(*new_entry));
    new_entry->key = key;
    new_entry->value = value;
    new_entry->next = NULL;

    return new_entry;
}

void hmap_entry_free(HMapEntry* entry) {
    HMapEntry* cur = entry;
    while(cur != NULL) {
        HMapEntry* next = cur->next;
        free(cur);
        cur = next;
    }
}

static unsigned long hash(int key) {
    unsigned long hash = 5381;

    for(size_t i = 0; i < sizeof(key); i++) {
        unsigned char c = (key >> (i * 8)) & 0xFF;
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }

    return hash;
}

static size_t hmap_key_to_index(HMap* map, int key) {
    return hash(key) % map->nbuckets;
}

void hmap_init(HMap* map, size_t nbuckets) {
    map->buckets = calloc(nbuckets, sizeof(*map->buckets));
    map->nbuckets = nbuckets;
    map->count = 0;
    da_init(map->keys);
}

void hmap_set(HMap* map, int key, void* value) {
    size_t idx = hmap_key_to_index(map, key);

    if(map->buckets[idx] == NULL) {
        da_append(map->keys, key);
        map->buckets[idx] = hmap_entry_new(key, value);
        map->count++;
        return;
    }

    HMapEntry* cur = map->buckets[idx];
    while(cur->next != NULL) {
        if(cur->key == key) {
            break;
        }
        cur = cur->next;
    }

    if(cur->key == key) {
        cur->value = value;
    } else {
        da_append(map->keys, key);
        cur->next = hmap_entry_new(key, value);
        map->count++;
    }
}

bool hmap_has(HMap* map, int key) {
    size_t idx = hmap_key_to_index(map, key);

    HMapEntry* cur = map->buckets[idx];
    while(cur != NULL) {
        if(cur->key == key) {
            break;
        }
        cur = cur->next;
    }

    return cur != NULL;
}

void* hmap_get(HMap* map, int key) {
    size_t idx = hmap_key_to_index(map, key);

    HMapEntry* cur = map->buckets[idx];
    while(cur != NULL) {
        if(cur->key == key) {
            break;
        }
        cur = cur->next;
    }

    return cur ? cur->value : NULL;
}

void hmap_del(HMap* map, int key) {
    size_t idx = hmap_key_to_index(map, key);

    HMapEntry* cur = map->buckets[idx];
    HMapEntry* prev = NULL;
    while(cur != NULL) {
        if(cur->key == key) {
            break;
        }
        prev = cur;
        cur = cur->next;
    }

    if(cur == NULL) { // entry not found
        return;
    }

    if(prev != NULL) {
        prev->next = NULL;
    } else {
        map->buckets[idx] = NULL;
    }
    da_remove_val(map->keys, key);
    hmap_entry_free(cur);
    map->count--;
}

void hmap_foreach(HMap* map, void (*visit)(HMapEntry* entry)) {
    for(size_t i = 0; i < map->nbuckets; i++) {
        HMapEntry* cur = map->buckets[i];
        while(cur != NULL) {
            visit(cur);
            cur = cur->next;
        }
    }
}

void hmap_print(HMap* map) {
    hmap_foreach(map, hmap_entry_print);
}

void hmap_free(HMap* map) {
    for(size_t i = 0; i < map->nbuckets; i++) {
        hmap_entry_free(map->buckets[i]);
    }
    free(map->buckets);
    da_free(map->keys);
}
#endif // _HASHMAP_H_
