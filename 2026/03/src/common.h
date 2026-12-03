#ifndef _COMMON_H
#define _COMMON_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#define eprintln(fmt, ...) fprintf(stderr, fmt "\n", ##__VA_ARGS__)
#ifndef RELEASE
#define DEBUG_PRINT(fmt, ...) eprintln(fmt, ##__VA_ARGS__)
#else
#define DEBUG_PRINT(fmt, ...)
#endif

static char* content;
static size_t width = 0;
static size_t height = 0;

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

#endif // _COMMON_H
