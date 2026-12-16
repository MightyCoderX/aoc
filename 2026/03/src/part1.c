#include "common.h"

// Counts squares that have the p0 as their top-left corner
// 0...1
// .....
// .....
// .....
// 2...3
size_t count_squares_with_point(Point* p0) {
    Point p1, p2, p3;
    p1 = point(p0->x, p0->y);
    size_t squarec = 0;
    while(p1.x < width - 1) {
        p1.x++;

        if(peekc(p1) != '#') continue;
        // DEBUG_PRINT("found point on same line (%zu, %zu), c=%d", p1.x, p1.y, peekc(p1));

        size_t l = p1.x - p0->x;
        // NOTE: adding p0.y to the side length l solved the problem!
        p2 = point(p0->x, p0->y + l);
        p3 = point(p1.x, p2.y);

        if(inbounds(p2) && inbounds(p3) && peekc(p2) == '#' && peekc(p3) == '#') {
            DEBUG_PRINT("found square (%d, %d), (%d, %d), (%d, %d), (%d, %d)", p0->x, p0->y, p1.x,
                p1.y, p2.x, p2.y, p3.x, p3.y);
            squarec++;
        }
    }

    return squarec;
}

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    read_file(input_file);

#ifndef RELEASE
    print_map();
    eprintln();
#endif

    int squarec = count_squares();
    printf("%d\n", squarec);

    fclose(input_file);
    return 0;
}
