#ifndef _COMMON_H
#define _COMMON_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define eprintln(fmt, ...) fprintf(stderr, fmt "\n", ##__VA_ARGS__)
#ifndef RELEASE
#define DEBUG_PRINT(fmt, ...) eprintln(fmt, ##__VA_ARGS__)
#else
#define DEBUG_PRINT(fmt, ...)
#endif

// Remove duplicates from *sorted* array
void uniq(void* base, size_t nmemb, size_t size, size_t* new_len) {
    size_t oi = 0;

    void* prev_elem = NULL;
    for(size_t i = 0; i < nmemb; i++) {
        size_t offset = i * size;
        void* curr_elem = (char*)base + offset;

        if(prev_elem == NULL || (prev_elem != NULL && memcmp(curr_elem, prev_elem, size) != 0)) {
            size_t offset = oi * size;
            memcpy((char*)base + offset, curr_elem, size);
            oi++;
        }

        prev_elem = curr_elem;
    }

    *new_len = oi;
}

#endif // _COMMON_H
