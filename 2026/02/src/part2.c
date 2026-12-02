#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "common.h"

int ascending(const void* a, const void* b) {
    int n1 = *(int*)a;
    int n2 = *(int*)b;
    return n2 - n1;
}

char map[] = { 'o', 'y', 'g', 'b', 'v', 'r' };

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    int cap = 100;
    int* prog_vals = malloc(cap * sizeof(int));
    int count = 0;

    char progc;
    while((progc = getc(input_file)) != EOF) {
        if(progc == '\n') continue;
        int val;
        switch(progc) {
        case 'r':
            val = 5;
            break;
        case 'o':
            val = 0;
            break;
        case 'y':
            val = 1;
            break;
        case 'g':
            val = 2;
            break;
        case 'b':
            val = 3;
            break;
        case 'v':
            val = 4;
            break;
        default:
            fprintf(stderr, "expected one of 'roygbv' got %c\n", progc);
            exit(1);
        }

        if(count >= cap) {
            cap *= 2;
            prog_vals = realloc(prog_vals, cap * sizeof(int));
        }

        prog_vals[count++] = val;
    }

    qsort(prog_vals, count, sizeof(int), ascending);

    char* prog = malloc(count);
    for(int i = 0; i < count; i++) {
        prog[i] = map[prog_vals[i]];
    }
    free(prog_vals);

    int dist = 0;
    for(int i = 0; i < count; i++) {
        char progc = prog[i];
        char wp = '\0';

        if(progc == waypoints[pos]) {
            dist++;
            wp = nextwp();
        }

        while(progc != wp) {
            dist++;
            wp = nextwp();
        }
        printf("progc=%c\tnext_wp=%c\tdist=%d\n", progc, wp, dist);
    }
    free(prog);

    printf("%d\n", dist);

    fclose(input_file);
    return 0;
}
