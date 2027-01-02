#ifndef _TOKENIZER_H_
#define _TOKENIZER_H_

#include <ctype.h>
#include <stdlib.h>

#include "utils/chrvec.h"
#include "utils/io.h"
#include "utils/types.h"

// clang-format off
#define TOKENS                         \
    X("TOK_UNK",     TOK_UNK,    "")   \
    X("TOK_SPACE",   TOK_SPACE, " ")   \
    X("TOK_NL",      TOK_NL,    "\n") \
    X("TOK_ACC",     TOK_ACC,   "acc") \
    X("TOK_EQU",     TOK_EQU,   "=")   \
    X("TOK_NUM(%d)", TOK_NUM,   "%ld")    \
    X("TOK_ADD",     TOK_ADD,   "+")   \
    X("TOK_SUB",     TOK_SUB,   "-")   \
    X("TOK_IF",      TOK_IF,    "if")  \
    X("TOK_GT",      TOK_GT,    ">")   \
    X("TOK_LT",      TOK_LT,    "<")
// clang-format on

char* token_to_literal[] = {
#define X(name, id, str) str,
    TOKENS
#undef X
};

typedef enum {
#define X(name, id, str) id,
    TOKENS
#undef X
} TokenType;

typedef struct Token {
    TokenType type;
    struct Token* next;

    u64 line;
    u64 col;

    i64 num;
} Token;

Token* token_new(TokenType type, u64 line, u64 col) {
    Token* t = malloc(sizeof(*t));
    t->type = type;
    t->num = 0;
    t->next = NULL;
    t->line = line;
    t->col = col;
    return t;
}

void token_free(Token* t) {
    free(t);
}

void tokens_free(Token* first) {
    Token* cur = first;
    while(cur != NULL) {
        Token* next = cur->next;
        token_free(cur);
        cur = next;
    }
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
        if(cur->type != TOK_NL) {
            print_token(cur);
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

    u64 line = 1;
    u64 col = 1;
    Token* first = token_new(TOK_ACC, line, col);
    Token* tok = first;
    char c;
    while((c = getc(file)) != EOF) {
        if(c == ' ' || c == '\n') {
            if(tok->type == TOK_NUM) {
                i64 num = strtol(tokstr.chars, 0, 10);
                tok->num = num;
            }
            // eprintln("got token '%s' (%zu) at %lu:%lu", tokstr.chars, tokstr.len, line, col);

            Token* old_tok = tok;
            tok->line = line;
            tok->col = col;
            tok = token_new(TOK_UNK, line, col);
            old_tok->next = tok;

            col += tokstr.len + 1;
            if(c == '\n') {
                tok->type = TOK_NL;
                // eprintln("got token '\\n'");
                old_tok = tok;

                line++;
                col = 1;

                tok = token_new(old_tok->type, line, col);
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

    chrvec_free(&tokstr);

    return first;
}

void untokenize(Token* first) {
    Token* cur = first;
    while(cur != NULL) {
        Token* next = cur->next;
        if(cur->type == TOK_NUM) {
            printf("%ld", cur->num);
        } else if(cur->type == TOK_NL) {
            if(next != NULL) printf("\n");
        } else {
            printf("%s", token_to_literal[cur->type]);
        }
        if(cur->type != TOK_NL && next != NULL && next->type != TOK_NL) {
            printf(" ");
        }
        cur = cur->next;
    }
}

#endif
