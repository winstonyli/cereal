import sys, collections, re
src = open("/home/winstonyli/proto-runs/cmp.py").read().split("b = parse")[0]
exec(src)
P = parse(sys.argv[1])
ref = {k: v for k, v in P.items() if not v["tr"]}
print("unique-by-(file,fn) refused", len(ref), "of", len(P))
sole = collections.Counter(); anyc = collections.Counter()
for k, v in ref.items():
    rs = [r.strip() for r in v["why"].split(";")]
    rs = [re.sub(r"(the (pointer|object|pointer local) )\S+", r"\1X", r) for r in rs]
    for r in set(rs): anyc[r] += 1
    if len(set(rs)) == 1: sole[rs[0]] += 1
print("SOLE reasons"); 
for r, c in sole.most_common(25): print(c, r)
print("ANY reasons (selected)")
for r, c in anyc.most_common(40): print(c, r)
