#include <assert.h>
#include <stdio.h>

#include "utils/io.h"
#include "utils/types.h"

#include "parser.h"
#include "tokenizer.h"

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    Token* first = tokenize(input_file);
    eprintln("first=%p", first);
    print_tokens(first);

    // untokenize(first);

    // Token* cur = first;
    // while(cur != NULL) {
    //     print_token(cur);
    //     eprintln(" at %lu:%lu", cur->line, cur->col);
    //     cur = cur->next;
    // }

    i64 acc = 2026;
    parse(first, &acc);
    printf("%lu\n", acc);

    tokens_free(first);
    fclose(input_file);
    return 0;
}
