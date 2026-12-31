#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "utils/io.h"
#include "utils/types.h"

u64 tri(int n) {
    return ((u64)n * ((u64)n + 1)) / 2;
}

double inv_tri(u64 t) {
    return (sqrt(1.0 + 8.0 * (double)t) - 1.0) / 2.0;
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
    eprintln("password_start: %ld", password_start);
    eprintln("password_len: %d", password_len);

    u64 wantlen = password_start + password_len;
    // least number of steps we would need to generate a
    // string long enough to contain the password
    int nsteps = ceil(inv_tri(wantlen));
    eprintln("nsteps=%d", nsteps);

    // now that I know the number of steps, I know that I need to
    // get a substring of the string at the step `nsteps` that starts at
    // password_start and is password_len long (the password)
    // NOTE: what is the character at any arbitrary index (or the substring directly)
    // knowing the above?

    exit(69);

    // for(int n = 0; n < nsteps; n++) {
    //     for(int i = n + n; i >= n; i--) {
    //         char c = seed.chars[i];
    //         // eprintf("%c", c);
    //         chrvec_push(&seed, c);
    //     }
    //     // eprintln();
    //     for(int i = 0; i < n; i++) {
    //         eprintf(" ");
    //     }
    //     eprintln("%.*s", n + 1, &seed.chars[n]);
    // }

    printf("%.*s\n", password_len, &seed.chars[password_start - 1]);

    chrvec_free(&seed);
    fclose(input_file);
    return 0;
}
