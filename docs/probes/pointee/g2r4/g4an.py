# usage: g4an.py <base_dir> <new_dir> : counts for both, and what the new lost / gained (deduped by function name, as ~/cp/cmp10.py)
import sys, re, collections
src = open("/home/winstonyli/proto-runs/cmp.py").read().split("b = parse")[0]
exec(src)
def uni(d):
    p = parse(d); u = {}
    for (f, fn), v in sorted(p.items()):
        if fn not in u or (v["tr"] and not u[fn]["tr"]): u[fn] = dict(v, file=f)
    return u
def pg(v): return sum(1 for g in v["goals"] if g[1] == "proved")
def reach(v): return v["tr"] and bool(v["goals"])
def full(v): return reach(v) and all(g[1] == "proved" for g in v["goals"])
def tot(u): return (len(u), sum(v["tr"] for v in u.values()), sum(reach(v) for v in u.values()), sum(bool(full(v)) for v in u.values()), sum(pg(v) for v in u.values()), sum(len(v["goals"]) for v in u.values()))
B, N = sys.argv[1], sys.argv[2]
b, n = uni(B), uni(N)
tb, tn = tot(b), tot(n)
print("cols: functions translated reaching fully_proved proved_goals goals")
print("base", tb); print("new ", tn); print("delta", tuple(y - x for x, y in zip(tb, tn)))
lt = [k for k in b if b[k]["tr"] and not n.get(k, {"tr": False})["tr"]]
lr = [k for k in b if reach(b[k]) and not reach(n.get(k, {"tr": False, "goals": []}))]
lp = [(k, pg(b[k]), pg(n[k])) for k in b if k in n and b[k]["tr"] and n[k]["tr"] and pg(n[k]) < pg(b[k])]
lf = [k for k in b if full(b[k]) and not full(n.get(k, {"tr": False, "goals": []}))]
print("LOST translated", lt); print("LOST reaching", lr); print("LOST proved-goal count", lp); print("LOST fully proved", lf)
print("missing from new", [k for k in b if k not in n])
nt = sorted(k for k in n if n[k]["tr"] and not b.get(k, {"tr": False})["tr"])
nr = sorted(k for k in n if reach(n[k]) and not reach(b.get(k, {"tr": False, "goals": []})))
print("newly translated", len(nt), "newly reaching", len(nr))
