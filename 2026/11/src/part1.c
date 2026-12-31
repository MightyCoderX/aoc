#include <ctype.h>
#include <stdio.h>

#include "utils/chrvec.h"
#include "utils/io.h"
#include "utils/types.h"
// #include "common.h"

// clang-format off
#define TOKENS                         \
    X("TOK_UNK",     TOK_UNK,    "")   \
    X("TOK_SPACE",   TOK_SPACE, " ")   \
    X("TOK_NL",      TOK_NL,    "\\n") \
    X("TOK_ACC",     TOK_ACC,   "acc") \
    X("TOK_EQU",     TOK_EQU,   "=")   \
    X("TOK_NUM(%d)", TOK_NUM,   "")    \
    X("TOK_ADD",     TOK_ADD,   "+")   \
    X("TOK_SUB",     TOK_SUB,   "-")   \
    X("TOK_IF",      TOK_IF,    "if")  \
    X("TOK_GT",      TOK_GT,    ">")   \
    X("TOK_LT",      TOK_LT,    "<")
// clang-format on

typedef enum {
#define X(name, id, str) id,
    TOKENS
#undef X
} TokenType;

typedef struct Token {
    TokenType type;
    struct Token* next;

    int num;
} Token;

Token* token_new(TokenType type) {
    Token* t = malloc(sizeof(*t));
    t->type = type;
    t->num = 0;
    t->next = NULL;
    return t;
}

void token_free(Token* t) {
    free(t);
}

char* toktype_to_str(TokenType type) {
    switch(type) {
#define X(name, id, str) \
    case id:             \
        return name;
        TOKENS
#undef X
    }

    return "INVALID TOKEN";
}

void print_token(Token* tok) {
    if(tok->type == TOK_NUM) {
        eprintf(toktype_to_str(TOK_NUM), tok->num);
    } else {
        eprintf("%s", toktype_to_str(tok->type));
    }
}

void print_tokens(Token* first) {
    Token* cur = first;
    while(cur != NULL) {
        print_token(cur);
        if(cur->type != TOK_NL) {
            eprintf(" ");
        } else {
            eprintln();
        }
        cur = cur->next;
    }
    eprintln();
}

Token* tokenize(FILE* file) {
    ChrVec tokstr = chrvec_new();

    Token* first = token_new(TOK_ACC);
    Token* tok = first;
    char c;
    while((c = getc(file)) != EOF) {
        if(c == ' ' || c == '\n') {
            if(tok->type == TOK_NUM) {
                int num = atoi(tokstr.chars);
                tok->num = num;
            }
            eprintln("got token '%s' (%zu)", tokstr.chars, tokstr.len);

            Token* old_tok = tok;
            tok = token_new(TOK_UNK);
            old_tok->next = tok;

            // if(c == ' ') {
            //     tok->type = TOK_SPACE;
            //     eprintln("got token ' '");
            if(c == '\n') {
                tok->type = TOK_NL;
                // eprintln("got token '\\n'");
                old_tok = tok;

                tok = token_new(old_tok->type);
                old_tok->next = tok;
            }

            chrvec_set(&tokstr, "");

        } else if(isdigit(c)) {
            if(tokstr.len == 0) tok->type = TOK_NUM;
            chrvec_push(&tokstr, c);
        } else if(isalpha(c)) {
            if(tokstr.len == 0) {
                if(c == 'a')
                    tok->type = TOK_ACC;
                else if(c == 'i')
                    tok->type = TOK_IF;
            }
            chrvec_push(&tokstr, c);
        } else if(c == '+') {
            tok->type = TOK_ADD;
            chrvec_push(&tokstr, c);
        } else if(c == '-') {
            char nc = getc(file);
            if(isdigit(nc)) {
                tok->type = TOK_NUM;
                chrvec_push(&tokstr, c);
                ungetc(nc, file);
                continue;
            }
            ungetc(nc, file);
            tok->type = TOK_SUB;
            chrvec_push(&tokstr, c);
        } else if(c == '>') {
            tok->type = TOK_GT;
            chrvec_push(&tokstr, c);
        } else if(c == '<') {
            tok->type = TOK_LT;
            chrvec_push(&tokstr, c);
        } else if(c == '=') {
            tok->type = TOK_EQU;
            chrvec_push(&tokstr, c);
        } else {
            PANIC("got invalid character '%c'", c);
        }
    }

    return first;
}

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

    // i64 acc = 2026;

    fclose(input_file);
    return 0;
}
