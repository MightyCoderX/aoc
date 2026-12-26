#include "common.h"

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    ChrVec seed = chrvec_new();
    int password_start = 0;
    int password_len = 0;

    parse_file(input_file, &seed, &password_start, &password_len);
    password_len += 100000000000000; // ofc this can't work
    // both because it overflows any C number type and most importantly
    // because it takes waay to long probably till the heat death of the universe

    eprintln("seed: %s", seed.chars);
    eprintln("password_start: %d", password_start);
    eprintln("password_len: %d", password_len);

    for(int n = 0; (int)seed.len < password_start + password_len; n++) {
        for(int i = n + n; i >= n; i--) {
            char c = seed.chars[i];
            chrvec_push(&seed, c);
        }
    }

    printf("%.*s\n", password_len, &seed.chars[password_start - 1]);

    chrvec_free(&seed);
    fclose(input_file);
    return 0;
}
