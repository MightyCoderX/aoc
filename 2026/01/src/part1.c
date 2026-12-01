#include <stdio.h>

#include "common.h"

#define SIZE 1000

int compare(const void* a, const void* b) {
    int n1 = ((Entry*)a)->count;
    int n2 = ((Entry*)b)->count;
    return n2 - n1;
}

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "input.txt";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    Entry nums[SIZE] = { 0 };
    init_array(nums, SIZE);

    count_occurrences(input_file, nums, SIZE);

    qsort(nums, SIZE, sizeof(Entry), compare);

    printf("%d\n", nums[0].num * nums[1].num * nums[2].num);

    fclose(input_file);
    return 0;
}
