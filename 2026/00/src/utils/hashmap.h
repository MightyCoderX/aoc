/*
 * Basic String to void* hashmap implementation
 * - fixed size backing buckets array
 * - not dynamic thus no rehashing
 * - list of keys to allow for easier looping
 * - depends on my generic dynamic array library
 */

#ifndef _HASHMAP_H_
#define _HASHMAP_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dynamic_array.h"

typedef struct HMapEntry HMapEntry;

struct HMapEntry {
    char* key;
    void* value;
    HMapEntry* next;
};

typedef void (*hmap_free_value_t)(void* val);

typedef struct {
    HMapEntry** buckets;
    size_t nbuckets;
    size_t count;
    char** keys;
    hmap_free_value_t value_free_func;
} HMap;

HMapEntry* hmap_entry_new(HMap* map, char* key, void* value);
void hmap_entry_print(HMap* map, HMapEntry* entry, size_t index);
void hmap_entry_free(HMap* map, HMapEntry* entry);
void hmap_bucket_free(HMap* map, HMapEntry* entry);

void hmap_init(HMap* map, size_t nbuckets);
bool hmap_has(HMap* map, char* key);
void hmap_set(HMap* map, char* key, void* value);
HMapEntry* hmap_get_entry(HMap* map, char* key);
void* hmap_get(HMap* map, char* key);
void hmap_del(HMap* map, char* key);
void hmap_foreach(HMap* map, void (*visit)(HMap* map, HMapEntry* entry, size_t index));
void hmap_print(HMap* map);
void hmap_free(HMap* map);

/* Implementation */

static unsigned long hash(char* key, size_t size) {
    unsigned long hash = 5381;

    for(size_t i = 0; i < size; i++) {
        int c = key[i];
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }

    return hash;
}

static size_t hmap_key_to_index(HMap* map, char* key) {
    return hash(key, strlen(key)) % map->nbuckets;
}

#if __STRICT_ANSI__ == 1
static char* strdup(const char* s) {
    char* n = malloc(strlen(s) + 1);
    memcpy(n, s, strlen(s) + 1);
    return n;
}
#endif

HMapEntry* hmap_entry_new(HMap* map, char* key, void* value) {
    HMapEntry* new_entry = malloc(sizeof(*new_entry));
    new_entry->key = strdup(key);
    new_entry->value = value;
    new_entry->next = NULL;
    da_append(map->keys, new_entry->key);
    map->count++;

    return new_entry;
}

void hmap_entry_free(HMap* map, HMapEntry* entry) {
    free(entry->key);
    if(map->value_free_func) {
        map->value_free_func(entry->value);
    }
    free(entry);
}

void hmap_bucket_free(HMap* map, HMapEntry* entry) {
    HMapEntry* cur = entry;
    while(cur != NULL) {
        HMapEntry* next = cur->next;
        hmap_entry_free(map, cur);
        cur = next;
    }
}

void hmap_init(HMap* map, size_t nbuckets) {
    map->buckets = calloc(nbuckets, sizeof(*map->buckets));
    map->nbuckets = nbuckets;
    map->count = 0;
    map->value_free_func = NULL;
    da_init(map->keys);
}

void hmap_set(HMap* map, char* key, void* value) {
    size_t idx = hmap_key_to_index(map, key);

    if(map->buckets[idx] == NULL) {
        map->buckets[idx] = hmap_entry_new(map, key, value);
        return;
    }

    HMapEntry* cur = map->buckets[idx];
    while(cur->next != NULL) {
        if(strcmp(cur->key, key) == 0) {
            break;
        }
        cur = cur->next;
    }

    if(strcmp(cur->key, key) == 0) {
        cur->value = value;
    } else {
        cur->next = hmap_entry_new(map, key, value);
    }
}

bool hmap_has(HMap* map, char* key) {
    size_t idx = hmap_key_to_index(map, key);

    HMapEntry* cur = map->buckets[idx];
    while(cur != NULL) {
        if(strcmp(cur->key, key) == 0) {
            break;
        }
        cur = cur->next;
    }

    return cur != NULL;
}

HMapEntry* hmap_get_entry(HMap* map, char* key) {
    size_t idx = hmap_key_to_index(map, key);

    HMapEntry* cur = map->buckets[idx];
    while(cur != NULL) {
        if(strcmp(cur->key, key) == 0) {
            break;
        }
        cur = cur->next;
    }

    return cur;
}

void* hmap_get(HMap* map, char* key) {
    HMapEntry* entry = hmap_get_entry(map, key);

    return entry ? entry->value : NULL;
}

void hmap_del(HMap* map, char* key) {
    size_t idx = hmap_key_to_index(map, key);

    HMapEntry* prev = NULL;
    HMapEntry* cur = map->buckets[idx];
    while(cur != NULL) {
        if(strcmp(cur->key, key) == 0) {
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

    for(size_t j = 0; j < da_len(map->keys); j++) {
        if(strcmp(map->keys[j], key) == 0) da_remove(map->keys, j);
    }

    hmap_entry_free(map, cur);

    map->count--;
}

void hmap_foreach(HMap* map, void (*visit)(HMap* map, HMapEntry* entry, size_t index)) {
    for(size_t i = 0; i < da_len(map->keys); i++) {
        char* key = map->keys[i];
        size_t idx = hmap_key_to_index(map, key);

        HMapEntry* cur = map->buckets[idx];
        while(cur != NULL) {
            if(strcmp(cur->key, key) == 0) {
                break;
            }
            cur = cur->next;
        }

        visit(map, cur, i);
    }
}

void hmap_print(HMap* map) {
    hmap_foreach(map, hmap_entry_print);
}

void hmap_free(HMap* map) {
    for(size_t i = 0; i < map->nbuckets; i++) {
        hmap_bucket_free(map, map->buckets[i]);
    }
    free(map->buckets);
    da_free(map->keys);
}
#endif // _HASHMAP_H_
