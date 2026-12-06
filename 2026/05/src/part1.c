#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "chrvec.h"
#include "common.h"

#define streq(s1, s2) (strcmp(s1, s2) == 0)

#define UNREACHABLE(s)                                                                             \
    eprintln("UNREACHABLE: %s", s);                                                                \
    exit(1)

#define OPERATIONS                                                                                 \
    X("PSH", PSH)                                                                                  \
    X("MUL", MUL)                                                                                  \
    X("DIV", DIV)                                                                                  \
    X("SED", SED)                                                                                  \
    X("OCT", OCT)                                                                                  \
    X("POP", POP)

typedef enum {
#define X(_, label) label,
    OPERATIONS
#undef X
} OpType;

typedef struct {
    OpType type;
    int n1;
    int n2;
} Operation;

const char* optype_to_str(OpType t) {
    switch(t) {
#define X(str, label)                                                                              \
    case label:                                                                                    \
        return str;
        OPERATIONS
#undef X
    }

    return "INVALID";
}

void print_op(Operation op) {
    switch(op.type) {
    case PSH:
        eprintf("[%d]", op.n1);
        break;
    case MUL:
        eprintf("[*%d]", op.n1);
        break;
    case DIV:
        eprintf("[/%d]", op.n1);
        break;
    case SED:
        eprintf("[%d->%d]", op.n1, op.n2);
        break;
    case OCT:
        eprintf("[oct]");
        break;
    case POP:
        eprintf("[bksp]");
        break;
    }
}

void print_ops(Operation* ops, int size) {
    for(int i = 0; i < size; i++) {
        print_op(ops[i]);
        eprintf(" ");
    }
    eprintln();
}

void parse_file(FILE* input_file, Operation* ops, int* opind) {
    *opind = 0;
    char c;
    int i = 0;
    Operation op = { 0 };
    while((c = getc(input_file)) != EOF) {
        if(isdigit(c)) {
            if(i == 0) {
                op.n1 = c - '0';
                i++;
            } else if(i == 1) {
                op.n2 = c - '0';
                i++;
            } else {
                eprintln("c='%c', pos=%ld", c, ftell(input_file));
                UNREACHABLE("cannot have more than 2 digits for button");
            }
        } else if(c == ']') {
            i = 0;
            ops[(*opind)++] = op;
            op = (Operation) { 0 };
        } else if(c != '[' && c != ' ') {
            char black_hole[4];
            switch(c) {
            case 'o':
                op.type = OCT;
                fread(black_hole, 1, 2, input_file);
                break;
            case 'b':
                op.type = POP;
                fread(black_hole, 1, 3, input_file);
                break;
            case '*':
                op.type = MUL;
                break;
            case '/':
                op.type = DIV;
                break;
            case '-':
                op.type = SED;
                getc(input_file); // eat '>'
            }
        }
    }
}

typedef struct {
    Operation* ops;
    int nops;
} Program;

#define tochr(digit) ((char)(digit + '0'))
#define toint(chr) ((int)(chr - '0'))
#define atoi(str) strtol(str, NULL, 10)

int interperet_program(Program prog) {
    ChrVec value = chrvec_new();
    chrvec_append(&value, '0');

    for(int i = 0; i < prog.nops; i++) {
        Operation* op = &prog.ops[i];
        int v;
        switch(op->type) {
        case PSH:
            v = atoi(value.chars);
            if(v == 0) {
                value.len--;
            }
            chrvec_append(&value, tochr(op->n1));
            break;
        case MUL:
            v = atoi(value.chars) * op->n1;
            chrvec_setf(&value, "%d", v);
            break;
        case DIV:
            v = atoi(value.chars) / op->n1;
            chrvec_setf(&value, "%d", v);
            break;
        case SED:
            chrvec_tr_chr(&value, tochr(op->n1), tochr(op->n2));
            break;
        case OCT:
            v = atoi(value.chars);
            chrvec_setf(&value, "%o", v);
            break;
        case POP:
            chrvec_pop(&value);
            break;
        }
        print_op(*op);
        eprintln(" value: %s", value.chars);
    }

    int v = atoi(value.chars);
    chrvec_free(&value);

    return v;
}

#define arrlen(arr) (sizeof(arr) / sizeof(arr[0]))

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    Operation possible_ops[100] = { 0 };
    int opind = 0;

    parse_file(input_file, possible_ops, &opind);
    eprintf("possible ops: \n\t");
    print_ops(possible_ops, opind);

    // NOTE: simple test of all instructions, should output 4
    //
    // Operation ops1[] = {
    //     { PSH, 9 },
    //     { MUL, 2 },
    //     { OCT },
    //     { SED, 2, 8 },
    //     { DIV, 2 },
    //     { POP },
    // };
    //
    // Program prog = { ops1, arrlen(ops1) };
    // int res = interperet_program(prog);
    // assert(res == 4);
    // eprintln("%d", res);

    // loop through all 3 ops combinations (with repetition)
    // of `opind' buttons (`opind' choose 3)

    fclose(input_file);
    return 0;
}
