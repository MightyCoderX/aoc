#include <math.h>
#include <stdio.h>

#include "common.h"
#include "utils/chrvec.h"
#include "utils/io.h"
#include "utils/types.h"

static u64 tri(int n) {
    return ((u64)n * ((u64)n + 1)) / 2;
}

static double inv_tri(u64 t) {
    return (sqrt(1.0 + 8.0 * (double)t) - 1.0) / 2.0;
}

char get_char_at_pos(char* seed, int seedlen, u64 pos) {
    u64 idx = pos - 1;

    if(idx < (u64)seedlen) {
        return seed[idx];
    }

    u64 step = ceil(inv_tri(pos - seedlen));
    eprintln("at step %lu you have enough string that %lu can be a pos", step, pos);

    u64 chunk_len = step;
    eprintln("the character you want is in a chunk that is %lu long", chunk_len);

    u64 curlen = seedlen + tri(step);
    u64 prevlen = curlen - chunk_len;
    eprintln("the string is %lu long now and was %lu long one step ago", curlen, prevlen);

    u64 chunk_idx = chunk_len - (idx - prevlen) - 1;
    eprintln("the index into the chunk you want is %lu", chunk_idx);

    u64 new_pos = step + chunk_idx;
    eprintln("the new pos is going to be %lu\n", new_pos);

    return get_char_at_pos(seed, seedlen, new_pos);
}

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    ChrVec seed = chrvec_new();
    u64 password_start = 0;
    int password_len = 0;

    parse_file(input_file, &seed, (int*)&password_start, &password_len);
    password_start += 100000000000000;

    eprintln("seed: %s", seed.chars);
    eprintln("password_start: %lu", password_start);
    eprintln("password_len: %d", password_len);
    eprintln();

    u64 password_end = password_start + password_len;

    ChrVec password = chrvec_new();
    for(u64 i = password_start; i < password_end; i++) {
        char c = get_char_at_pos(seed.chars, seed.len, i);
        chrvec_push(&password, c);
    }
    chrvec_free(&seed);

    printf("%s\n", password.chars);

    chrvec_free(&password);
    fclose(input_file);
    return 0;
}
