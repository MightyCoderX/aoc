def get_matches_of_all_substrings(s):
    matches = {}
    for ws in range(1, len(s) + 1):
        for i in range(len(s) - ws + 1):
            seg = s[i : i + ws]
            if seg in matches:
                continue
            for j in range(len(s) - ws + 1):
                sub = s[j : j + ws]
                if seg == sub:
                    # print(f"{seg} is equal to {sub} at {j}")
                    if not seg in matches:
                        matches[seg] = []
                    matches[seg].append(j)
    return matches


if __name__ == "__main__":
    s = "hello world hello world hello world hellworld hellworld day 123"
    matches = get_matches_of_all_substrings(s)
    repeating = {k: f"({len(v)}) {v}" for k, v in matches.items() if len(v) > 1}
    print(f"{s=}")
    print(f"{len(matches)=}")
    print(f"{matches["hello"]=}")
    print(f"{matches["world"]=}")
    print(f"{len(repeating)=}")
