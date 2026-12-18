import sys, collections
src = open("/home/winstonyli/proto-runs/cmp.py").read().split("b = parse")[0]
exec(src)
P = parse(sys.argv[1])
tr = collections.defaultdict(set)
for l in open("trace.txt"):
    f, fn, k = l.split()[:3]; tr[(f + ".txt", fn)].add(k)
want = sys.argv[2:]
for (f, fn), v in sorted(P.items()):
    if fn in want:
        np_ = [g for g in v["goals"] if g[1] != "proved"]
        print(f, fn, "TR" if v["tr"] else "REFUSED: " + v["why"][:200], "goals=%d np=%d" % (len(v["goals"]), len(np_)), sorted(tr.get((f, fn), [])))
        for g in np_: print("     ", g[0], g[2][:80])
