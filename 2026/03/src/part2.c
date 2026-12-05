#include "common.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>

float dist(Point* p0, Point* p1) {
    return hypotf((long)p1->x - (long)p0->x, (long)p1->y - (long)p0->y);
}

float angle(Point* p0, Point* p1) {
    return atan2((long)p1->y - (long)p0->y, (long)p1->x - (long)p0->x);
}

float deg(float rad) {
    return (rad * 360) / (2 * M_PI);
}

//  0
//     2
//
// 3
//    1
size_t count_rotated_squares_with_point(Point* p0) {
    Point p1, p2, p3;
    size_t squarec = 0;

    p1 = point(p0->x + 1, p0->y + 1);
    while(inbounds(p1)) {
        if(peekc(p1) == '#') {
            float d = dist(p0, &p1);
            float a = angle(p0, &p1);
            float l = d / sqrtf(2);

            eprintln(
                "found diagonal from (%zu, %zu) to (%zu, %zu), side=%f, d=%f, angle=%f rad (%f°)",
                p0->x, p0->y, p1.x, p1.y, l, d, a, deg(a));

            // FIX: should replace these kind of calculations with discrete ones, these
            // might be why we miss some squares, cause we might miss p2 an p3
            float m = d / 2;
            float xm = p0->x + cos(a) * m;
            float ym = p0->y + sin(a) * m;
            Point mp = point(ceilf(xm), ceilf(ym));

            eprintln("found midpoint (%zd, %zd)", mp.x, mp.y);

            // FIX: Same as previous FIX
            float p2_x = mp.x + cos(a - M_PI_2) * m;
            float p2_y = mp.y + sin(a - M_PI_2) * m;
            p2 = point(ceilf(p2_x), ceilf(p2_y));

            eprintln("found p2 (%zu, %zu)", p2.x, p2.y);

            // FIX: Same as previous FIX
            float p3_x = mp.x - cos(a - M_PI_2) * m;
            float p3_y = mp.y - sin(a - M_PI_2) * m;
            p3 = point(ceilf(p3_x), ceilf(p3_y));

            eprintln("found p3 (%zu, %zu)", p3.x, p3.y);

            if(inbounds(p2) && inbounds(p3) && peekc(p2) == '#' && peekc(p3) == '#') {
                eprintln("found square");
                squarec++;
            }
            eprintln();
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
