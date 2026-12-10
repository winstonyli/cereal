import sys, os, collections, re
src = open("/home/winstonyli/proto-runs/cmp.py").read().split("b = parse")[0]
exec(src)
OUT = os.path.expanduser("~/g2r4/out/")
def uni(d):
    p = parse(d); u = {}
    for (f, fn), v in sorted(p.items()):
        if fn not in u or (v["tr"] and not u[fn]["tr"]): u[fn] = dict(v, file=f)
    return u
b, v1, ca, cb, v2, v3 = (uni(OUT + x) for x in ("base", "v1", "ca", "cb", "v2", "v3"))
def rch(u, k): return u.get(k, {"tr": False})["tr"] and bool(u[k]["goals"])
def tr(u, k): return u.get(k, {"tr": False})["tr"]
newr = [k for k in v1 if rch(v1, k) and not rch(b, k)]
c = collections.Counter()
for k in newr:
    na, nb = tr(ca, k), tr(cb, k)
    c["a alone suffices" if na else "b alone suffices" if nb else "needs a+b both"] += 1
print("v1 newly reaching", len(newr), dict(c))
# v3 over v1: what c adds
newr3 = [k for k in v3 if rch(v3, k) and not rch(v1, k)]
print("v3 reaching beyond v1:", len(newr3), "newly translated beyond v1:", sum(1 for k in v3 if tr(v3, k) and not tr(v1, k)))
# union of single-flag gains vs combined
ua = {k for k in v3 if tr(v3, k) and not tr(b, k)}
us = {k for k in ua if tr(ca, k) or tr(cb, k) or tr(v2, k)}
print("v3 gain", len(ua), "of which already by one flag alone", len(us), "needing a combination", len(ua - us))
