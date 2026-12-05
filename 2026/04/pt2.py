#!/usr/bin/env python3

from sys import argv


def matches(barcode, prog):
    n = len(barcode)
    m = len(prog)
    j = 0
    while j < n:
        for i in range(min(n - j, m)):
            bc = barcode[j + i]
            ins = prog[i]
            if bc != "?" and bc != ins:
                return False
        j += m

    return True


color_to_index = {
    "r": 0,
    "o": 1,
    "y": 2,
    "g": 3,
    "b": 4,
    "v": 5,
}


def color_asc(a):
    return color_to_index[a]


def dispositions_r(S: list | str, k) -> list[tuple]:
    if k == 0:
        return [()]

    res = []
    for i in range(len(S)):
        for e in dispositions_r(S, k - 1):
            res.append((S[i], *e))

    return res


with open(argv[1] if len(argv) == 2 else "/dev/stdin") as f:
    broken_barcode = "".join([line[:-1] for line in f])

    prog = "".join(list(dict.fromkeys([c for c in broken_barcode if c != "?"])))
    print(f"found unique instructions {prog=}")

    min_prog = prog
    if not matches(broken_barcode, prog):
        min_prog = prog
        done = False
        for k in range(len(prog), len(broken_barcode) + 1):
            print(f"trying with program of length {k=} ({len(prog) ** k})")
            for d in dispositions_r(prog, k):
                candidate = str("".join(d))
                if matches(broken_barcode, candidate):
                    min_prog = str(candidate)
                    done = True
                    break
            if done:
                break

    print(len(min_prog))
