#include "common.h"

size_t count_squares_with_point(Point* p0) {
    return count_straight_squares_with_point(p0);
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
