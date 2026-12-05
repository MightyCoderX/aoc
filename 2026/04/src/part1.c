#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

#define COLORS                                                                                     \
    X(0, 'r')                                                                                      \
    X(1, 'o')                                                                                      \
    X(2, 'y')                                                                                      \
    X(3, 'g')                                                                                      \
    X(4, 'b')                                                                                      \
    X(5, 'v')

// #define X(i, c) c,
// static const char colors[6] = { COLORS };
// #undef X

size_t color_to_idx(char clr) {
    switch(clr) {
#define X(i, c)                                                                                    \
    case c:                                                                                        \
        return i;
        COLORS
#undef X
    case '?':
        return 6;
    default:
        abort();
    }
}

int color_asc(const void* a, const void* b) {
    char c1 = *(char*)a;
    char c2 = *(char*)b;
    size_t c1_i = color_to_idx(c1);
    size_t c2_i = color_to_idx(c2);
    return c1_i - c2_i;
}

bool matches(char* barcode, char* prog) {
    const size_t ins_len = strlen(prog);
    while(*barcode != '\0') {
        for(size_t i = 0; i < strlen(barcode) && i < ins_len; i++) {
            if(barcode[i] != '?' && barcode[i] != prog[i]) {
                return false;
            }
        }
        barcode += ins_len;
    }

    return true;
}

void printer(char* ins, size_t barcode_len, char* out) {
    size_t ins_len = strlen(ins);

    for(size_t i = 0; i < barcode_len; i++) {
        out[i] = ins[i % ins_len];
    }
    out[barcode_len] = '\0';
}

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    size_t total_instructions = 0;
    char barcode[16] = { 0 };
    while(fgets(barcode, sizeof(barcode), input_file) != NULL) {
        // replace newline at end with \0
        char* nl = strrchr(barcode, '\n');
        if(nl) *nl = '\0';

        // get length of broken barcode
        size_t bc_len = strnlen(barcode, sizeof(barcode));

        // get smallest possible instruction sequence (program) comprised of the
        // unique characters in the broken barcode by sorting the caracters in
        // ascending rainbow color order (roygbv) then removing duplicates
        char program[16] = { 0 };
        strncpy(program, barcode, sizeof(program));

        qsort(program, bc_len, 1, color_asc);
        char* qm = strchr(program, '?');
        if(qm) *qm = '\0';

        size_t prog_len = strlen(program);
        uniq(program, prog_len, 1, &prog_len);
        program[prog_len] = '\0';

        size_t insc = 0;
        if(prog_len == 0) {
            insc = 1;
        } else {
            eprintln("min prog: %s", program);
            if(!matches(barcode, program)) {
                for(size_t i = prog_len; i < bc_len; i++) {
                    //try all combinations here of length i here
                    // 1. get a combo
                    // 2. print it to the barcod len
                    // 3. check if it matches
                }
            } else {
                eprintln("program %s matches barcode %s", program, barcode);
            }

            insc = strnlen(program, bc_len);
        }
        total_instructions += insc;

        // eprintln("\n");
    }
    fclose(input_file);

    printf("%zu\n", total_instructions);

    return 0;
}
