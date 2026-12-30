#include "common.h"
#include "utils/io.h"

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

    eprintln("seed: %s", seed.chars);
    eprintln("password_start: %d", password_start);
    eprintln("password_len: %d", password_len);

    // NOTE: trying to find a repeating pattern I can use to get a
    // slice of the seed starting at any arbitrary position or
    // maybe just skip enough steps so the algo is feasible in
    // a reasonable time
    eprintln("%s", seed.chars);
    for(int n = 0; (int)seed.len < password_start + password_len; n++) {
        for(int i = n + n; i >= n; i--) {
            char c = seed.chars[i];
            chrvec_push(&seed, c);
        }
        eprintln("%.*s", n + 1, &seed.chars[n]);
    }

    printf("%.*s\n", password_len, &seed.chars[password_start - 1]);

    chrvec_free(&seed);
    fclose(input_file);
    return 0;
}
