/*
 * Basic int to void* hashmap implementation
 * - fixed size backing buckets array
 * - not dynamic thus no rehashing
 * - list of keys to allow for easier looping
 * - depends on my generic dynamic array library
 */

#ifndef _IHASH_MAP_H_
#define _IHASH_MAP_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "dynamic_array.h"

typedef struct IHMapEntry IHMapEntry;

struct IHMapEntry {
    int key;
    void* value;
    IHMapEntry* next;
};

typedef void (*ihmap_free_value_t)(void* val);

typedef struct {
    IHMapEntry** buckets;
    size_t nbuckets;
    size_t count;
    int* keys;
    ihmap_free_value_t value_free_func;
} IHMap;

IHMapEntry* ihmap_entry_new(IHMap* map, int key, void* value);
void ihmap_entry_print(IHMap* map, IHMapEntry* entry, size_t index);
void ihmap_entry_free(IHMap* map, IHMapEntry* entry);
void ihmap_bucket_free(IHMap* map, IHMapEntry* entry);

void ihmap_init(IHMap* map, size_t nbuckets);
bool ihmap_has(IHMap* map, int key);
void ihmap_set(IHMap* map, int key, void* value);
IHMapEntry* ihmap_get_entry(IHMap* map, int key);
void* ihmap_get(IHMap* map, int key);
void ihmap_del(IHMap* map, int key);
void ihmap_foreach(IHMap* map, void (*visit)(IHMap* map, IHMapEntry* entry, size_t index));
void ihmap_print(IHMap* map);
void ihmap_free(IHMap* map);

/* Implementation */

static unsigned long hash(int key) {
    unsigned long hash = 5381;

    for(size_t i = 0; i < sizeof(key); i++) {
        unsigned char c = (key >> (i * 8)) & 0xFF;
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }

    return hash;
}

static size_t ihmap_key_to_index(IHMap* map, int key) {
    return hash(key) % map->nbuckets;
}

IHMapEntry* ihmap_entry_new(IHMap* map, int key, void* value) {
    IHMapEntry* new_entry = malloc(sizeof(*new_entry));
    new_entry->key = key;
    new_entry->value = value;
    new_entry->next = NULL;
    da_append(map->keys, key);
    map->count++;

    return new_entry;
}

void ihmap_entry_free(IHMap* map, IHMapEntry* entry) {
    if(map->value_free_func) {
        map->value_free_func(entry->value);
    }
    free(entry);
}

void ihmap_bucket_free(IHMap* map, IHMapEntry* entry) {
    IHMapEntry* cur = entry;
    while(cur != NULL) {
        IHMapEntry* next = cur->next;
        ihmap_entry_free(map, cur);
        cur = next;
    }
}

void ihmap_init(IHMap* map, size_t nbuckets) {
    map->buckets = calloc(nbuckets, sizeof(*map->buckets));
    map->nbuckets = nbuckets;
    map->count = 0;
    map->value_free_func = NULL;
    da_init(map->keys);
}

void ihmap_set(IHMap* map, int key, void* value) {
    size_t idx = ihmap_key_to_index(map, key);

    if(map->buckets[idx] == NULL) {
        map->buckets[idx] = ihmap_entry_new(map, key, value);
        return;
    }

    IHMapEntry* cur = map->buckets[idx];
    while(cur->next != NULL) {
        if(cur->key == key) {
            break;
        }
        cur = cur->next;
    }

    if(cur->key == key) {
        cur->value = value;
    } else {
        cur->next = ihmap_entry_new(map, key, value);
    }
}

bool ihmap_has(IHMap* map, int key) {
    size_t idx = ihmap_key_to_index(map, key);

    IHMapEntry* cur = map->buckets[idx];
    while(cur != NULL) {
        if(cur->key == key) {
            break;
        }
        cur = cur->next;
    }

    return cur != NULL;
}

IHMapEntry* ihmap_get_entry(IHMap* map, int key) {
    size_t idx = ihmap_key_to_index(map, key);

    IHMapEntry* cur = map->buckets[idx];
    while(cur != NULL) {
        if(cur->key == key) {
            break;
        }
        cur = cur->next;
    }

    return cur;
}

void* ihmap_get(IHMap* map, int key) {
    IHMapEntry* entry = ihmap_get_entry(map, key);

    return entry ? entry->value : NULL;
}

void ihmap_del(IHMap* map, int key) {
    size_t idx = ihmap_key_to_index(map, key);

    IHMapEntry* cur = map->buckets[idx];
    IHMapEntry* prev = NULL;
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
        prev->next = cur->next;
    } else {
        map->buckets[idx] = cur->next;
    }

    da_remove_val(map->keys, key);

    ihmap_entry_free(map, cur);

    map->count--;
}

void ihmap_foreach(IHMap* map, void (*visit)(IHMap* map, IHMapEntry* entry, size_t index)) {
    for(size_t i = 0; i < da_len(map->keys); i++) {
        int key = map->keys[i];
        size_t idx = ihmap_key_to_index(map, key);

        IHMapEntry* cur = map->buckets[idx];
        while(cur != NULL) {
            if(cur->key == key) {
                break;
            }
            cur = cur->next;
        }

        visit(map, cur, i);
    }
}

void ihmap_print(IHMap* map) {
    ihmap_foreach(map, ihmap_entry_print);
}

void ihmap_free(IHMap* map) {
    for(size_t i = 0; i < map->nbuckets; i++) {
        ihmap_entry_free(map, map->buckets[i]);
    }
    free(map->buckets);
    da_free(map->keys);
}
#endif // _IHASH_MAP_H_
