#ifndef _LOCMAP_H_
#define _LOCMAP_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "dynamic_array.h"

typedef struct LMapEntry LMapEntry;

struct LMapEntry {
    Vec2i key;
    Location* value;
    LMapEntry* next;
};

typedef void (*lmap_free_value_t)(void* val);

typedef struct {
    LMapEntry** buckets;
    size_t nbuckets;
    size_t count;
    Vec2i** keys;
    lmap_free_value_t value_free_func;
} LMap;

LMapEntry* lmap_entry_new(LMap* map, Vec2i key, Location* value);
void lmap_entry_free(LMap* map, LMapEntry* entry);
void lmap_bucket_free(LMap* map, LMapEntry* entry);
void lmap_entry_compare(LMapEntry* e1, LMapEntry* e2);

void lmap_init(LMap* map, size_t nbuckets);
bool lmap_has(LMap* map, Vec2i* key);
void lmap_set(LMap* map, Vec2i* key, Location* value);
Location* lmap_get(LMap* map, Vec2i* key);
void lmap_del(LMap* map, Vec2i* key);
void lmap_foreach(LMap* map, void (*visit)(LMap* map, LMapEntry* entry, size_t index));
void lmap_entry_print(LMap* map, LMapEntry* entry, size_t index);
void lmap_print(LMap* map);
void lmap_free(LMap* map);

/* Implementation */

static unsigned long _lmap_hash(void* key, size_t size) {
    unsigned long hash = 5381;

    for(size_t i = 0; i < size; i++) {
        int c = ((unsigned char*)(key))[i];
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }

    return hash;
}

static size_t lmap_key_to_index(LMap* map, Vec2i* key) {
    return _lmap_hash(key, sizeof(*key)) % map->nbuckets;
}

LMapEntry* lmap_entry_new(LMap* map, Vec2i key, Location* value) {
    LMapEntry* new_entry = malloc(sizeof(*new_entry));
    new_entry->key = key;
    new_entry->value = value;
    new_entry->next = NULL;
    da_append(map->keys, &new_entry->key);

    return new_entry;
}

void lmap_entry_free(LMap* map, LMapEntry* entry) {
    if(map->value_free_func) {
        map->value_free_func(entry->value);
    }
    free(entry);
}

void lmap_bucket_free(LMap* map, LMapEntry* entry) {
    LMapEntry* cur = entry;
    while(cur != NULL) {
        LMapEntry* next = cur->next;
        lmap_entry_free(map, cur);
        cur = next;
    }
}

bool lmap_key_eq(Vec2i* v1, Vec2i* v2) {
    return v1->x == v2->x && v1->y == v2->y;
}

void lmap_init(LMap* map, size_t nbuckets) {
    map->buckets = calloc(nbuckets, sizeof(*map->buckets));
    map->nbuckets = nbuckets;
    map->count = 0;
    map->value_free_func = NULL;
    da_init(map->keys);
}

void lmap_set(LMap* map, Vec2i* key, Location* value) {
    size_t idx = lmap_key_to_index(map, key);

    if(map->buckets[idx] == NULL) {
        map->buckets[idx] = lmap_entry_new(map, *key, value);
        map->count++;
        return;
    }

    LMapEntry* cur = map->buckets[idx];
    while(cur->next != NULL) {
        if(lmap_key_eq(&cur->key, key)) {
            break;
        }
        cur = cur->next;
    }

    if(lmap_key_eq(&cur->key, key)) {
        cur->value = value;
    } else {
        cur->next = lmap_entry_new(map, *key, value);
        map->count++;
    }
}

bool lmap_has(LMap* map, Vec2i* key) {
    size_t idx = lmap_key_to_index(map, key);

    LMapEntry* cur = map->buckets[idx];
    while(cur != NULL) {
        if(lmap_key_eq(&cur->key, key)) {
            break;
        }
        cur = cur->next;
    }

    return cur != NULL;
}

Location* lmap_get(LMap* map, Vec2i* key) {
    size_t idx = lmap_key_to_index(map, key);

    LMapEntry* cur = map->buckets[idx];
    while(cur != NULL) {
        if(lmap_key_eq(&cur->key, key)) {
            break;
        }
        cur = cur->next;
    }

    return cur ? cur->value : NULL;
}

void lmap_del(LMap* map, Vec2i* key) {
    size_t idx = lmap_key_to_index(map, key);

    LMapEntry* prev = NULL;
    LMapEntry* cur = map->buckets[idx];
    LMapEntry* next = cur->next;
    while(cur != NULL) {
        next = cur->next;
        if(lmap_key_eq(&cur->key, key)) {
            break;
        }
        prev = cur;
        cur = cur->next;
    }

    if(cur == NULL) { // entry not found
        return;
    }

    if(prev != NULL) {
        prev->next = next;
    } else {
        map->buckets[idx] = next;
    }
    da_remove_val(map->keys, key);
    lmap_entry_free(map, cur);

    map->count--;
}

void lmap_foreach(LMap* map, void (*visit)(LMap* map, LMapEntry* entry, size_t index)) {
    for(size_t i = 0; i < da_len(map->keys); i++) {
        Vec2i* key = map->keys[i];
        size_t idx = lmap_key_to_index(map, key);

        LMapEntry* cur = map->buckets[idx];
        while(cur != NULL) {
            if(lmap_key_eq(&cur->key, key)) {
                break;
            }
            cur = cur->next;
        }

        visit(map, cur, i);
    }
}

void lmap_print(LMap* map) {
    lmap_foreach(map, lmap_entry_print);
}

void lmap_free(LMap* map) {
    for(size_t i = 0; i < map->nbuckets; i++) {
        lmap_bucket_free(map, map->buckets[i]);
    }
    free(map->buckets);
    da_free(map->keys);
}
#endif // _LOCMAP_H_
