#include "common.h"

#include <math.h>

float dist(Point* p0, Point* p1) {
    return hypotf((long)p1->x - (long)p0->x, (long)p1->y - (long)p0->y);
}

float angle(Point* p0, Point* p1) {
    return atan2((long)p1->y - (long)p0->y, (long)p1->x - (long)p0->x);
}

float deg(float rad) {
    return (rad * 360) / (2 * M_PI);
}

size_t count_rotated_squares_with_point(Point* p0) {
    Point p1, p2, p3;
    size_t squarec = 0;

    p1 = point(p0->x + 1, p0->y + 1);
    while(inbounds(p1)) {
        if(peekc(p1) == '#') {
            float d = dist(p0, &p1);
            float a = angle(p0, &p1);

            // NOTE: do we use side p0p1 as diagonal or any one side?
            // how do we get the other 2 points in each case?

            // p2 = point(); ??
            // p3 = point(); ??

            eprintln("dist between (%zu, %zu) and (%zu, %zu) = %f, angle=%f rad (%f°)", p0->x,
                p0->y, p1.x, p1.y, d, a, deg(a));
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
    print_map();
    eprintln();
#endif

    int squarec = count_squares();
    printf("%d\n", squarec);

    fclose(input_file);
    return 0;
}
