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
    total_progs_len = 0
    while l := f.readline():
        broken_barcode = l[:-1]

        prog = "".join(sorted({c for c in broken_barcode if c != "?"}, key=color_asc))
        if prog == "":
            prog = "r"

        m = matches(broken_barcode, prog)

        min_prog = prog
        if not m:
            min_prog = prog
            done = False
            for k in range(len(prog), len(broken_barcode) + 1):
                for d in dispositions_r(prog, k):
                    m = matches(broken_barcode, "".join(d))
                    if m:
                        min_prog = str("".join(d))
                        done = True
                        break
                if done:
                    break

        total_progs_len += len(min_prog)

    print(total_progs_len)
