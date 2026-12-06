#include <assert.h>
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
    X("NIL", NIL)                                                                                  \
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

void print_op(Operation* op) {
    switch(op->type) {
    case PSH:
        eprintf("[%d]", op->n1);
        break;
    case MUL:
        eprintf("[*%d]", op->n1);
        break;
    case DIV:
        eprintf("[/%d]", op->n1);
        break;
    case SED:
        eprintf("[%d->%d]", op->n1, op->n2);
        break;
    case OCT:
        eprintf("[oct]");
        break;
    case POP:
        eprintf("[bksp]");
        break;
    case NIL:
        break;
    }
}

void print_ops(Operation* ops, int size) {
    for(int i = 0; i < size; i++) {
        print_op(&ops[i]);
        eprintf(" ");
    }
    eprintln();
}

#define tochr(digit) ((char)(digit + '0'))
#define toint(chr) ((int)(chr - '0'))
#define atoi(str) strtol(str, NULL, 10)

void parse_file(FILE* input_file, Operation* ops, int* opind) {
    *opind = 0;
    char c;
    int i = 0;
    Operation op = { 0 };
    while((c = getc(input_file)) != EOF) {
        if(isdigit(c)) {
            if(i == 0) {
                op.n1 = toint(c);
                i++;
            } else if(i == 1) {
                op.n2 = toint(c);
                i++;
            } else {
                eprintln("c='%c', pos=%ld", c, ftell(input_file));
                UNREACHABLE("cannot have more than 2 digits for button");
            }

            if(op.type == NIL) {
                op.type = PSH;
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

int eval_operation(ChrVec* value, Operation* op) {
    int v = -1;
    switch(op->type) {
    case PSH:
        v = atoi(value->chars);
        if(v == 0) {
            chrvec_pop(value);
        }
        chrvec_push(value, tochr(op->n1));
        break;
    case MUL:
        v = atoi(value->chars);
        if(v == 0) break;
        v *= op->n1;
        chrvec_setf(value, "%d", v);
        break;
    case DIV:
        v = atoi(value->chars);
        if(v == 0) break;
        v /= op->n1;
        chrvec_setf(value, "%d", v);
        break;
    case SED:
        v = atoi(value->chars);
        if(v == 0) break;
        chrvec_tr_chr(value, tochr(op->n1), tochr(op->n2));
        break;
    case OCT:
        v = atoi(value->chars);
        if(v == 0) break;
        chrvec_setf(value, "%o", v);
        break;
    case POP:
        chrvec_pop(value);
        break;
    case NIL:
        break;
    }

    return atoi(value->chars);
}

int eval_program(Program prog) {
    ChrVec value = chrvec_from_cstr("0");

    for(int i = 0; i < prog.nops; i++) {
        Operation* op = &prog.ops[i];
        eval_operation(&value, op);
        print_op(op);
        eprintln(" value: %s", value.chars);
    }

    int v = atoi(value.chars);
    chrvec_free(&value);

    return v;
}

struct OpCombo {
    int n;
    Operation op1, op2, op3;
};

struct OpCombo calculate_combo(Operation* possible_ops, int opind, int n) {
    struct OpCombo combo = { 0 };
    combo.n = n;

    ChrVec display_value = chrvec_from_cstr("0");

    for(int i = 0; i < opind; i++) {
        Operation op1 = possible_ops[i];
        int v = eval_operation(&display_value, &op1);
        combo.op1 = op1;
        if(v == n) {
            goto end;
        }

        for(int j = 0; j < opind; j++) {
            ChrVec old_val1 = chrvec_dup(&display_value);
            Operation op2 = possible_ops[j];
            int v = eval_operation(&display_value, &op2);
            combo.op2 = op2;
            if(v == n) {
                chrvec_free(&old_val1);
                goto end;
            }

            for(int k = 0; k < opind; k++) {
                ChrVec old_val2 = chrvec_dup(&display_value);
                Operation op3 = possible_ops[k];
                int v = eval_operation(&display_value, &op3);
                combo.op3 = op3;
                if(v == n) {
                    chrvec_free(&old_val1);
                    chrvec_free(&old_val2);
                    goto end;
                }

                chrvec_free(&display_value);
                display_value = old_val2;
            }

            chrvec_free(&display_value);
            display_value = old_val1;
        }
        chrvec_set(&display_value, "0");
    }

    assert(combo.op1.type == NIL && combo.op2.type == NIL && combo.op3.type == NIL);

end:

    if(combo.op1.type != NIL) {
        assert(atoi(display_value.chars) == n);
    }
    chrvec_free(&display_value);

    return combo;
}

int op_sum_numbers(Operation* op) {
    return op->n1 + op->n2;
}

int main(int argc, char** argv) {
    char* file_path = argc >= 2 ? argv[1] : "/dev/stdin";
    FILE* input_file = fopen(file_path, "r");
    if(input_file == NULL) {
        perror("failed to open input file");
        return 1;
    }

    Operation possible_ops[100] = { 0 };

    // skip to have nil at the beginning, works cause possible_ops is 0 initialized
    int opind = 1;
    // nil at the beginning makes it so numbers
    // which don't need any operations (only zero)
    // get found at the start

    parse_file(input_file, possible_ops, &opind);

    // skip to have nil at the end, works cause possible_ops is 0 initialized
    opind++;
    // nil at the end makes it so whenever no combination
    // is found for a number the operations of the combo
    // automatically end up NIL type, so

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

    // TODO: Invert logic, find all numbers through evaluating all combinations
    // and to evaluate them maybe it's better to have 3 separate loops
    // one for 1 ops one for 2 and 1 for 3

    int sum = 0;
    int max_times = 0;
    for(int n = 0;; n++) {
        struct OpCombo combo = calculate_combo(possible_ops, opind, n);

        // no combo found for n
        if(combo.op1.type == NIL && n > 0) {
            assert(combo.op2.type == NIL && combo.op3.type == NIL);
            max_times++;

            // HACK: lol
            if(max_times == 1000) {
                break;
            }

            continue;
        }

        eprintf("%d: ", combo.n);
        print_op(&combo.op1);
        print_op(&combo.op2);
        print_op(&combo.op3);
        eprintln();

        sum += op_sum_numbers(&combo.op1);
        sum += op_sum_numbers(&combo.op2);
        sum += op_sum_numbers(&combo.op3);
        sum += n; // count combo.n
    }
    printf("%d\n", sum);

    fclose(input_file);
    return 0;
}
