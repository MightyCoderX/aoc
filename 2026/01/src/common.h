#ifndef _COMMON_H
#define _COMMON_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int num;
    int count;
} Entry;

void init_array(Entry* arr, int size) {
    for(int i = 0; i < size; i++) {
        arr[i] = (Entry) { .num = i, .count = 0 };
    }
}

void print_array(Entry* arr, int size) {
    for(int i = 0; i < size; i++) {
        printf("%d: %d\n", arr[i].num, arr[i].count);
    }
}

void count_occurrences(FILE* input_file, Entry* out_arr, int size) {
    char c;
    char buf[8];
    int bufc = 0;

    while((c = fgetc(input_file)) != EOF) {
        if(c == '\n') {
            buf[bufc] = '\0';
            int num = atoi(buf);
            bufc = 0;

            if(num >= size) {
                fprintf(stderr, "%d is out of range [%d, %d]\n", num, 0, size);
                exit(1);
            }

            out_arr[num].count++;
        } else {
            buf[bufc++] = c;
        }
    }
}
#endif
