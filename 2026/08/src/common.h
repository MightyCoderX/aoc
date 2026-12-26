#ifndef _COMMON_H
#define _COMMON_H

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "utils/chrvec.h"

#define arrlen(arr) (sizeof(arr) / sizeof(arr[0]))

static inline bool streq(const char* s1, const char* s2) {
    return strcmp(s1, s2) == 0;
}

/* Sample file format
 *
 * Seed: abcde
 * Password start: 60
 * Password length: 8
 */
void parse_file(FILE* file, ChrVec* out_seed, int* out_pw_start, int* out_pw_len) {
    char c;
    bool parsing_key = true;
    ChrVec key = chrvec_new();
    ChrVec value = chrvec_new();
    while((c = getc(file)) != EOF) {
        if(c == ':') {
            if(parsing_key) {
                chrvec_push(&key, '\0');
                getc(file); // skip space
                parsing_key = false;
            }
        } else if(c == '\n') {
            if(parsing_key) {
                PANIC("unexpected end of line when parsing key!");
            }

            if(streq(key.chars, "Seed")) {
                chrvec_cat(out_seed, value.chars);
            } else if(streq(key.chars, "Password start")) {
                *out_pw_start = atoi(value.chars);
            } else if(streq(key.chars, "Password length")) {
                *out_pw_len = atoi(value.chars);
            }

            chrvec_set(&key, "");
            chrvec_set(&value, "");
            parsing_key = true;
        } else {
            if(parsing_key) {
                chrvec_push(&key, c);
            } else {
                chrvec_push(&value, c);
            }
        }
    }
    chrvec_free(&key);
    chrvec_free(&value);
}

#endif // _COMMON_H
