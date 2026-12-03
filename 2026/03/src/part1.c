#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "common.h"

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

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    // read whole file and calculate width an height
    size_t cap = 256;
    content = malloc(cap);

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
    eprintln("file read, i=%zu\n", i);
    eprintln("width=%zu, height=%zu", width, height);
#ifndef RELEASE
    print_map();
#endif
    eprintln();

    // find squares
    // 0...1
    // .....
    // .....
    // .....
    // 2...3
    eprintln("searching squares...");
    int squarec = 0;
    for(size_t y = 0; y < height; y++) {
        for(size_t x = 0; x < width; x++) {
            Point p0 = point(x, y);
            if(peekc(p0) != '#') continue;

            Point p1, p2, p3;
            p1 = point(p0.x, p0.y);

            while(p1.x < width - 1) {
                p1.x++;

                if(peekc(p1) != '#') continue;
                // DEBUG_PRINT("found point on same line (%zu, %zu), c=%d", p1.x, p1.y, peekc(p1));

                size_t l = p1.x - p0.x;
                // NOTE: adding p0.y to the side length l solved the problem!
                p2 = point(p0.x, p0.y + l);
                p3 = point(p1.x, p2.y);

                if(inbounds(p2) && inbounds(p3) && peekc(p2) == '#' && peekc(p3) == '#') {
                    DEBUG_PRINT("found square (%zu, %zu), (%zu, %zu), (%zu, %zu), (%zu, %zu)", p0.x,
                        p0.y, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y);
                    squarec++;
                }
            }
        }
    }
    eprintln("found %d squares\n", squarec);

    printf("%d\n", squarec);

    fclose(input_file);
    return 0;
}
