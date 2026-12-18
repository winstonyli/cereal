import sys, re, collections
src = open("/home/winstonyli/proto-runs/cmp.py").read().split("b = parse")[0]
exec(src)
P = parse(sys.argv[1])
tr = collections.defaultdict(set)
for l in open(sys.argv[2]):
    f, fn, k = l.split()[:3]; tr[(f + ".txt", fn)].add(k)
def status(k):
    v = P.get(k)
    if v is None: return "?"
    if not v["tr"]: return "REFUSED"
    np_ = [g for g in v["goals"] if g[1] != "proved"]
    return "translated goals=%d notproved=%d" % (len(v["goals"]), len(np_))
cat = collections.Counter()
for k in sorted(tr):
    kinds = tr[k]
    if kinds & {"CSTORE_SELF_ADV", "CSTORE_SELF0"}:
        print("SELF", k, sorted(kinds), status(k))
print()
ref = [k for k,v in P.items() if not v["tr"] and "re-pointed" in v["why"]]
print("re-pointed refusals", len(ref))
c2 = collections.Counter()
for k in sorted(ref):
    ks = sorted(x for x in tr.get(k, ()) if x.startswith("RD_REFUSE"))
    c2[tuple(ks)] += 1
    print(k, ks, "CSEL" if tr.get(k, set()) & {"CSTORE_SELF_ADV","CSTORE_SELF0"} else "", "| other reasons:", P[k]["why"].replace("a pointer read after the function may have re-pointed it","@@")[:160])
print(c2)
