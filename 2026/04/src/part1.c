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

#define X(i, c) c,
static const char colors[6] = { COLORS };
#undef X

size_t color_to_idx(char clr) {
    switch(clr) {
#define X(i, c)                                                                                    \
    case c:                                                                                        \
        return i;
        COLORS
#undef X
    case '?':
        return 0;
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

void uniq(char* base, size_t len) {
    char lc = '\0';
    size_t oi = 0;
    for(size_t i = 0; i < len; i++) {
        char c = base[i];

        if(c != lc && c != '?') {
            base[oi++] = c;
        }

        lc = c;
    }

    base[oi] = '\0';
}

bool matches(char* broken, char* ins) {
    const size_t ins_len = strlen(ins);
    while(*broken != '\0') {
        eprintln("checking if %s and %s match", broken, ins);
        for(size_t i = 0; i < strlen(broken) && i < ins_len; i++) {
            if(broken[i] != '?' && broken[i] != ins[i]) {
                eprintln("%c != %c", broken[i], ins[i]);
                return false;
            }
        }
        broken += ins_len;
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
        char* nl = strrchr(barcode, '\n');
        if(nl) *nl = '\0';
        size_t len = strnlen(barcode, sizeof(barcode));
        eprintln("broken barcode: %s", barcode);

        char instructions[16] = { 0 };
        strncpy(instructions, barcode, len);
        qsort(instructions, len, 1, color_asc);
        uniq(instructions, len);
        size_t ins_len = strnlen(instructions, len);

        size_t insc = 0;
        if(ins_len == 0) {
            insc = 1;
        } else {
            if(!matches(barcode, instructions)) {
                for(size_t i = ins_len; i < len; i++) {
                    //try all combinations here
                }
            } else {
                eprintln("instruction %s matches %s", instructions, barcode);
            }

            insc = strnlen(instructions, len);
        }
        total_instructions += insc;

        eprintln("\n");
    }

    printf("%zu\n", total_instructions);

    fclose(input_file);
    return 0;
}
