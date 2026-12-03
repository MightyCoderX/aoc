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

char* content;
size_t width = 0;
size_t height = 0;

typedef struct {
    size_t x;
    size_t y;
} Point;

char ipeekc(size_t x, size_t y) {
    size_t idx = y * width + x;
    assert(idx < width * height);
    return content[idx];
}

#define peekc(p) _peekc(&(p))
char _peekc(Point* p) {
    return ipeekc(p->x, p->y);
}

#define point(x, y)                                                                                \
    (Point) {                                                                                      \
        (x), (y)                                                                                   \
    }

#define inbounds(p) _inbounds(&(p))
bool _inbounds(Point* p) {
    return p->x < width && p->y < height;
}

void print_map() {
    for(size_t y = 0; y < height; y++) {
        for(size_t x = 0; x < width; x++) {
            putc(content[y * width + x], stderr);
        }
        putc('\n', stderr);
    }
}

char* read_file(FILE* input_file) {
    size_t cap = 256;
    char* content = malloc(cap);

    size_t i = 0;
    char pc = '\0';
    while(true) {
        char c = getc(input_file);
        if(c == '\n' || c == EOF) {
            if(height == 0) width = i;
            if(pc != '\n') height++;
            if(c == EOF) break;
            pc = c;
            continue;
        }

        if(i >= cap) {
            cap *= 2;
            content = realloc(content, cap);
        }
        content[i++] = c;
        pc = c;
    }
    content[i] = '\0';
    DEBUG_PRINT("file read, size=%zu\n", i);
    DEBUG_PRINT("width=%zu, height=%zu", width, height);

    return content;
}

// Counts squares that have the p0 as their top-left corner
// 0...1
// .....
// .....
// .....
// 2...3
size_t count_squares_with_point(Point* p0);

// Count all squares in map
size_t count_squares() {
    DEBUG_PRINT("counting squares...");
    size_t squarec = 0;
    for(size_t y = 0; y < height; y++) {
        for(size_t x = 0; x < width; x++) {
            Point p0 = point(x, y);
            if(peekc(p0) != '#') continue;

            squarec += count_squares_with_point(&p0);
        }
    }
    DEBUG_PRINT("found %zu squares\n", squarec);

    return squarec;
}

#endif // _COMMON_H
