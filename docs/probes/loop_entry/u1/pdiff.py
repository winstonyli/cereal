import sys, re
def parse(fn):
    r = {}; cur = []
    for ln in open(fn, errors="replace"):
        m = re.match(r"^  (\S+)\s+(proved|not proved \(\w+\))\s+(.*)$", ln.rstrip())
        if m: cur.append((m.group(1), m.group(3), m.group(2)))
        m = re.match(r"^(\w+): (\d+ proved|unsupported)", ln)
        if m:
            r[m.group(1)] = cur; cur = []
    return r
a = parse(sys.argv[1]); b = parse(sys.argv[2])
for f in a:
    if f not in b: print("MISSING", f); continue
    A = {(l, t): s for l, t, s in a[f]}; B = {(l, t): s for l, t, s in b[f]}
    for k in A:
        if A[k] != B.get(k): print(f, k[0], k[1], ":", A[k], "->", B.get(k))
    for k in B:
        if k not in A: print(f, "NEW", k, B[k])
