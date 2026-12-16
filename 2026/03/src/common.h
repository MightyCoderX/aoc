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

char* grid;
int width = 0;
int height = 0;

typedef struct {
    int x;
    int y;
} Point;

char ipeekc(int x, int y) {
    int idx = y * width + x;
    assert(idx < (width * height) && idx >= 0);
    return grid[idx];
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
    return (p->x >= 0 && p->x < width) && (p->y >= 0 && p->y < height);
}

void print_map(void) {
    for(int y = 0; y < height; y++) {
        for(int x = 0; x < width; x++) {
            putc(grid[y * width + x], stderr);
        }
        putc('\n', stderr);
    }
}

void read_file(FILE* input_file) {
    size_t cap = 256;
    grid = malloc(cap);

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
            grid = realloc(grid, cap);
        }
        grid[i++] = c;
        pc = c;
    }
    grid[i] = '\0';
    DEBUG_PRINT("file read, size=%zu", i);
    DEBUG_PRINT("width=%d, height=%d", width, height);
}

size_t count_squares_with_point(Point* p0);

// Count all squares in map
size_t count_squares(void) {
    DEBUG_PRINT("counting squares...");
    size_t squarec = 0;
    for(int y = 0; y < height; y++) {
        for(int x = 0; x < width; x++) {
            Point p0 = point(x, y);
            if(peekc(p0) != '#') continue;

            squarec += count_squares_with_point(&p0);
        }
    }
    DEBUG_PRINT("found %zu squares\n", squarec);

    return squarec;
}

#endif // _COMMON_H
