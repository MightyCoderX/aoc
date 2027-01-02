#ifndef _PARSER_H_
#define _PARSER_H_

#include "tokenizer.h"
#include "utils/types.h"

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
#endif
