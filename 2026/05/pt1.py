import re
from itertools import product
from sys import argv

with open(argv[1] if len(argv) >= 2 else "/dev/stdin") as f:
    instructions = f.readline().removesuffix("\n").split(" ")


def eval_instruction(display: str, ins: str) -> str:
    if m := re.match(r"\[(\d)\]", ins):
        num = m.group(1)
        if display == "0":
            display = ""
        display += num
    elif m := re.match(r"\[\*(\d)\]", ins):
        num = m.group(1)
        display = str(int(display) * int(num))
    elif m := re.match(r"\[\/(\d)\]", ins):
        num = m.group(1)
        display = str(int(display) // int(num))
    elif m := re.match(r"\[(\d)->(\d)\]", ins):
        n1 = m.group(1)
        n2 = m.group(2)
        display = display.replace(n1, n2)
    elif ins == "[oct]":
        display = str(oct(int(display)))[2:]
    elif ins == "[bksp]":
        display = display[:-1]
        if display == "":
            display = "0"

    return display


programs = [
    *instructions,
    *product(instructions, repeat=2),
    *product(instructions, repeat=3),
]
nums = {}
for prog in programs:
    display = "0"
    for ins in prog:
        display = eval_instruction(display, ins)

    if display not in nums:
        nums[display] = prog

print(
    *[
        f"{key}: {''.join(nums[str(key)])}"
        for key in sorted([int(key) for key in nums])
    ],
    sep="\n",
)

print(sum(map(int, nums.keys())))
