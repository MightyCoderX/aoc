#include <assert.h>
#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "chrvec.h"
#include "common.h"
#include "intvec.h"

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
    X("POP", POP)                                                                                  \
    X("OUT", OUT)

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
    case OUT:
        eprintf("[print]");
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
    int v = atoi(value->chars);
    switch(op->type) {
    case PSH:
        if(v == 0) {
            chrvec_pop(value);
        }
        chrvec_push(value, tochr(op->n1));
        break;
    case MUL:
        if(v == 0) break;
        v *= op->n1;
        chrvec_setf(value, "%d", v);
        break;
    case DIV:
        if(v == 0) break;
        v /= op->n1;
        chrvec_setf(value, "%d", v);
        break;
    case SED:
        if(v == 0) break;
        chrvec_tr_chr(value, tochr(op->n1), tochr(op->n2));
        break;
    case OCT:
        if(v == 0) break;
        chrvec_setf(value, "%o", v);
        break;
    case POP:
        if(v == 0) break;
        chrvec_pop(value);
        break;
    case OUT:
        printf("%s\n", value->chars);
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
        // print_op(op);
        // eprintln(" value: %s", value.chars);
    }

    int v = atoi(value.chars);
    chrvec_free(&value);

    return v;
}

typedef struct {
    Operation op1, op2, op3;
    int n;
} OpCombo;

typedef struct {
    OpCombo* values;
    int count;
    int capacity;
} Combinations;

void combos_push(Combinations* combos, OpCombo* opc) {
    if(combos->count >= combos->capacity) {
        combos->capacity *= 2;
        combos->values = reallocarray(combos->values, combos->capacity, sizeof(combos->values[0]));
    }

    combos->values[combos->count++] = *opc;
}

void combos_insert(Combinations* combos, OpCombo* opc) {
    for(int i = 0; i < combos->count; i++) {
        if(combos->values[i].n == opc->n) {
            return;
        }
    }

    if(combos->count + 1 >= combos->capacity) {
        combos->capacity *= 2;
        combos->values = reallocarray(combos->values, combos->capacity, sizeof(combos->values[0]));
    }

    if(combos->count == 0) {
        combos_push(combos, opc);
        return;
    }

    int i = combos->count;
    while(i > 0 && combos->values[i - 1].n > opc->n) {
        combos->values[i] = combos->values[i - 1];
        i--;
    }

    combos->values[i] = *opc;

    combos->count++;
}

Combinations* calculate_all_combos(Operation* possible_ops, int opind) {
    Combinations* combos = calloc(1, sizeof(*combos));
    combos->capacity = 10;
    combos->count = 0;
    combos->values = calloc(combos->capacity, sizeof(combos->values[0]));
    combos_push(combos, &(OpCombo) { 0 });

    for(int i = 0; i < opind; i++) {
        OpCombo combo = { 0 };
        ChrVec display_value = chrvec_from_cstr("0");

        Operation op1 = possible_ops[i];

        switch(op1.type) {
        case NIL:
        case MUL:
        case DIV:
        case SED:
        case OCT:
        case POP:
            // skip combos that start with operations that don't do
            // anything when display_value is 0
            chrvec_free(&display_value);
            continue;
        case PSH:
        case OUT:
            break;
        }

        int v = eval_operation(&display_value, &op1);
        combo.op1 = op1;
        combo.n = v;
        combos_insert(combos, &combo);

        for(int j = 0; j < opind; j++) {
            ChrVec old_val1 = chrvec_dup(&display_value);
            Operation op2 = possible_ops[j];
            int v = eval_operation(&display_value, &op2);
            combo.op2 = op2;
            combo.n = v;
            combos_insert(combos, &combo);

            for(int k = 0; k < opind; k++) {
                ChrVec old_val2 = chrvec_dup(&display_value);
                Operation op3 = possible_ops[k];
                int v = eval_operation(&display_value, &op3);
                combo.op3 = op3;
                combo.n = v;
                combos_insert(combos, &combo);

                chrvec_free(&display_value);
                display_value = old_val2;
            }

            chrvec_free(&display_value);
            display_value = old_val1;
        }
        chrvec_free(&display_value);
    }

    return combos;
}

void intvec_insert_sorted_unique(IntVec* vec, int n) {
    if(intvec_contains(vec, n)) return;

    if(vec->count + 1 >= vec->capacity) {
        intvec_extend(vec);
    }

    if(vec->count == 0) {
        intvec_push(vec, n);
        return;
    }

    size_t i = vec->count;

    while(i > 0 && vec->values[i - 1] > n) {
        vec->values[i] = vec->values[i - 1];
        i--;
    }

    vec->values[i] = n;

    vec->count++;
}

void op_get_numbers(Operation* op, IntVec* nums) {
    intvec_insert_sorted_unique(nums, op->n1);
    intvec_insert_sorted_unique(nums, op->n2);
}

void combo_extract_numbers(OpCombo* cmb, IntVec* nums) {
    op_get_numbers(&cmb->op1, nums);
    op_get_numbers(&cmb->op2, nums);
    op_get_numbers(&cmb->op3, nums);
    intvec_insert_sorted_unique(nums, cmb->n);
}

bool is_valid_combo(OpCombo* combo) {
    Program p = { .ops = (Operation*)combo, .nops = 3 };
    int v = eval_program(p);

    return v == combo->n;
}

void print_combo(OpCombo* combo) {
    eprintf("%d: ", combo->n);
    print_op(&combo->op1);
    print_op(&combo->op2);
    print_op(&combo->op3);
    eprintln();
}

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

    // NOTE: simple test of all instructions, should output 4 then 255
    //
    // Operation ops1[] = {
    //     { PSH, 9 },
    //     { MUL, 2 },
    //     { OCT },
    //     { SED, 2, 8 },
    //     { DIV, 2 },
    //     { POP },
    //     { OUT },
    //     { POP },
    //     { PSH, 1 },
    //     { PSH, 2 },
    //     { PSH, 3 },
    //     { OCT },
    //     { OCT },
    //     { OUT },
    // };
    //
    // Program prog = { ops1, arrlen(ops1) };
    // eval_program(prog);
    // exit(69);

    // TODO: Invert logic, find all numbers through evaluating all combinations
    // and to evaluate them maybe it's better to have 3 separate loops
    // one for 1 ops one for 2 and 1 for 3

    Combinations* combos = calculate_all_combos(possible_ops, opind);

    IntVec nums = intvec_new();

    for(int i = 0; i < combos->count; i++) {
        OpCombo* combo = &combos->values[i];

        if(!is_valid_combo(combo)) {
            eprintf("Invalid combo found ");
            print_combo(combo);
        }

        print_combo(combo);

        combo_extract_numbers(combo, &nums);
    }
    free(combos->values);
    free(combos);

    int sum = 0;
    for(size_t i = 0; i < nums.count; i++) {
        sum += nums.values[i];
    }
    intvec_free(&nums);

    printf("%d\n", sum);

    fclose(input_file);
    return 0;
}
