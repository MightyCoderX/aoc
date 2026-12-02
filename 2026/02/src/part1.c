#include <stdio.h>

#include "common.h"

static const char waypoints[6] = { 'r', 'o', 'y', 'g', 'b', 'v' };
static int pos = 0;
char nextwp() {
    pos = (pos + 1) % sizeof(waypoints);
    return waypoints[pos];
}

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    int dist = 0;

    char progc;
    while((progc = getc(input_file)) != EOF) {
        if(progc == '\n') continue;

        char wp;
        if(progc == waypoints[pos]) {
            dist++;
            wp = nextwp();
        }

        while(progc != wp) {
            dist++;
            wp = nextwp();
        }
        printf("progc=%c     next_wp=%c    dist=%d\n", progc, wp, dist);
    }

    printf("%d\n", dist);

    fclose(input_file);
    return 0;
}
