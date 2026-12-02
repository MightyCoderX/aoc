#include <stdio.h>

#include "common.h"

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    char progc;
    while((progc = getc(input_file)) != EOF) {
        if(progc == '\n') continue;

        char wp = '\0';

        while(progc != wp) {
            wp = nextwp();
        }
        // printf("progc=%c     next_wp=%c    dist=%d\n", progc, wp, pos);
    }

    printf("%d\n", pos);

    fclose(input_file);
    return 0;
}
