#ifndef _MISC_H_
#define _MISC_H_

#include <stdbool.h>
#include <string.h>

#define arrlen(arr) (sizeof(arr) / sizeof(arr[0]))

static inline bool streq(const char* s1, const char* s2) {
    return strcmp(s1, s2) == 0;
}

#endif
