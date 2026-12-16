#include "common.h"

#include <stddef.h>
#include <stdio.h>

int mdist(Point* p0, Point* p1) {
    return abs(p1->x - p0->x) + abs(p1->y - p0->y);
}

Point diff(Point* p0, Point* p1) {
    return point(p1->x - p0->x, p1->y - p0->y);
}

//  0
//     1
//
// 3
//    2
size_t count_rotated_squares_with_point(Point* p0) {
    Point p1, p2, p3;
    size_t squarec = 0;

    p1 = point(p0->x + 1, p0->y + 1);
    while(inbounds(p1)) {
        if(peekc(p1) == '#') {
            Point offset = diff(p0, &p1);

            // count only squares where p1 is below and to the right of p0
            if(offset.y > 0 && offset.x > 0) {
                p2 = point(p1.x - offset.y, p1.y + offset.x);
                p3 = point(p2.x - offset.x, p2.y - offset.y);

                if(inbounds(p2) && inbounds(p3) && peekc(p2) == '#' && peekc(p3) == '#') {
                    DEBUG_PRINT("found square (%d, %d), (%d, %d), (%d, %d), (%d, %d)", p0->x, p0->y,
                        p1.x, p1.y, p2.x, p2.y, p3.x, p3.y);
                    squarec++;
                }
            }
        }

        if(p1.x + 1 < width)
            p1.x++;
        else {
            p1.x = 0;
            p1.y++;
        }
    }

    return squarec;
}

size_t count_squares_with_point(Point* p0) {
    int squarec = 0;
    squarec += count_straight_squares_with_point(p0);
    squarec += count_rotated_squares_with_point(p0);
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
    // print_map();
    eprintln();
#endif

    int squarec = count_squares();
    printf("%d\n", squarec);

    fclose(input_file);
    return 0;
}
