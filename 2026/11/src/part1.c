#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils/chrvec.h"
#include "utils/io.h"
#include "utils/types.h"
// #include "common.h"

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

bool check_if_expr(Token** p_first, i64 acc) {
    Token* first = *p_first;

    eprintln("checking if expression at the end for stmt at %lu:%lu", first->line, first->col);

    Token* last_operand = first;
    Token* if_tok = first;
    while(if_tok->type != TOK_IF && if_tok->type != TOK_NL) {
        last_operand = if_tok;
        if_tok = if_tok->next;
    }

    bool cond = true;

    eprintf("condition is ");
    if(if_tok->type == TOK_IF) {
        Token* first_operand = if_tok->next;
        Token* op = if_tok->next->next;
        Token* second = op->next;

        if(op->type == TOK_LT) {
            eprintf("%ld < %ld == ", acc, second->num);
            cond = acc < (i64)second->num;
        } else if(op->type == TOK_GT) {
            eprintf("%ld > %ld == ", acc, second->num);
            cond = acc > (i64)second->num;
        }

        if(!cond) {
            // remove if expr from token stream setting
            // last_operand's next to the acc on the next line
            last_operand->next = second->next->next;
            token_free(if_tok);
            token_free(first_operand);
            token_free(op);
            Token* nl = second->next;
            token_free(second);
            token_free(nl);
            first = last_operand->next;
        } else {
            // remove if expr from token stream setting
            // last_operand's next to NL
            last_operand->next = second->next;
            token_free(if_tok);
            token_free(first_operand);
            token_free(op);
            token_free(second);
        }
    }

    eprintf("%s", cond ? "true" : "false");
    eprintf(" (last_operand = ");
    print_token(last_operand);
    eprintln(")");
    if(!cond) {
        eprintf("skipped stmt, current tok %s at %lu:%lu", toktype_to_str(first->type), first->line,
            first->col);
    }

    *p_first = first;
    return cond;
}

void parse_stmt(Token** p_first, i64* acc) {
    if(*p_first == NULL) return;
    if((*p_first)->next == NULL) {
        *p_first = NULL;
        return;
    }

    Token* first = *p_first;

    eprintln("first token of stmt is %s at %lu:%lu", toktype_to_str(first->type), first->line,
        first->col);

    assert(first->type == TOK_ACC && first->next->type == TOK_EQU);

    first = (*p_first)->next->next; // skip "acc = "

    if(first->type == TOK_ACC) {
        if(!check_if_expr(&first, *acc)) goto ret;
        Token* op = first->next;
        Token* second = first->next->next;

        if(op->type == TOK_ADD) {
            *acc += second->num;
            eprintf("acc (%ld) = acc + %ld", *acc, second->num);
        } else {
            PANIC("expected TOK_ADD after acc, got %s", toktype_to_str(op->type));
        }
        first = second->next->next;
    } else if(first->type == TOK_NUM) {
        if(!check_if_expr(&first, *acc)) goto ret;
        Token* op = first->next;
        Token* second = first->next->next; // just acc only useful to skip
        if(op->type == TOK_SUB) {
            *acc = first->num - *acc;
            eprintln("acc (%ld) = %ld - acc", *acc, first->num);
        } else {
            PANIC("expected TOK_SUB after number, got %s at %lu:%lu", toktype_to_str(op->type),
                op->line, op->col);
        }
        first = second->next->next;
    } else {
        PANIC("first operand must be either acc or a number, got %s at %lu:%lu",
            toktype_to_str(first->type), first->line, first->col);
    }

ret:

    eprintln("\n");

    *p_first = first;
}

void parse(Token* first, i64* acc) {
    Token* cur = first;
    while(cur != NULL) {
        parse_stmt(&cur, acc);
    }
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
