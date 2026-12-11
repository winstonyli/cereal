# usage: g4rb.py <run> : read-back classes of the functions out/<run> (flags abL, patches 4 and 5) translates beyond out/base.
#   no-store  only T** loads, no pointer store
#   fi-clean  no load anywhere of a cell the function stores (a scan-time rule suffices)
#   fs0       such loads exist, all in region 0 before the first store of their cell in log order (stored cells unreadable in every loop region)
#   fs1       as fs0, and a load in a loop region is also fine when every store of its cell is outside all loop bodies, placed after the
#             region's head, and not logged earlier in that region (the store cannot have run before the load)
#   readback  a load that a store of its cell can precede
# A store on a sibling branch counts as preceding (log order): an over-count of read-backs.  unknown: a store whose holder is unresolved.
import sys, re, os, collections
src = open("/home/winstonyli/proto-runs/cmp.py").read().split("b = parse")[0]
exec(src)
OUT = os.path.expanduser("~/g2r4/out/")
run = sys.argv[1]
def uni(d):
    p = parse(d); u = {}
    for (f, fn), v in sorted(p.items()):
        if fn not in u or (v["tr"] and not u[fn]["tr"]): u[fn] = dict(v, file=f)
    return u
b, n = uni(OUT + "base"), uni(OUT + run)
def rch(u, k): return u.get(k, {"tr": False})["tr"] and bool(u[k]["goals"])
def full(u, k): return rch(u, k) and all(g[1] == "proved" for g in u[k]["goals"])
newt = sorted(k for k in n if n[k]["tr"] and not b.get(k, {"tr": False})["tr"])
logs = collections.defaultdict(list)       # (errfile, fn) -> [(kind, region, key, loc, a, b)]
for f in sorted(os.listdir(OUT + run + ".err")):
    for line in open(OUT + run + ".err/" + f, errors="replace"):
        m = re.match(r"G4LOG (\S+) (\S+) (ST|LD)@(\d+)@([^@\s]+)@(\d+)(?:@(\d+))?$", line.strip())
        if m: logs[(f, m.group(1))].append((m.group(3), int(m.group(4)), m.group(5), m.group(2), int(m.group(6)), int(m.group(7) or 0)))
def classify(ev):
    st = [e for e in ev if e[0] == "ST"]
    if not st: return "no-store", []
    keys = {e[2] for e in st}
    hits = [e for e in ev if e[0] == "LD" and e[2] in keys]
    if any(k.split(":")[1] == "-1" for k in keys): return "unknown", hits
    if not hits: return "fi-clean", []
    seen, bad0, bad1 = set(), [], []
    for e in ev:
        if e[0] == "ST": seen.add((e[1], e[2])); continue
        if e[2] not in keys: continue
        if e[1] != 0 or (0, e[2]) in seen: bad0.append(e)
        if (e[1], e[2]) in seen or (e[1] != 0 and any(s[2] == e[2] and (s[5] or s[4] < e[4]) for s in st)): bad1.append(e)
    return ("readback", bad1) if bad1 else ("fs1", bad0) if bad0 else ("fs0", hits)
order = ["no-store", "fi-clean", "fs0", "fs1", "readback", "unknown"]
cls, ex = {}, {}
for fn in newt:
    worst, wh = "no-store", []
    for (f, g), ev in logs.items():
        if g != fn: continue
        c, h = classify(ev)
        if order.index(c) >= order.index(worst): worst, wh = c, h
    cls[fn], ex[fn] = worst, wh
for name, sel in (("newly translated", newt), ("newly reaching", [k for k in n if rch(n, k) and not rch(b, k)]), ("newly fully proved", [k for k in n if full(n, k) and not full(b, k)])):
    c = collections.Counter(cls.get(k, "was-translated") for k in sel)
    print(name, len(sel), {k: c[k] for k in order + ["was-translated"] if c[k]})
for want in ("fs0", "fs1", "readback", "unknown"):
    print("==", want)
    for fn in newt:
        if cls[fn] == want:
            print("  ", fn, "reaching" if rch(n, fn) else "", sorted({(e[0], e[1], e[2], e[3]) for e in ex[fn]})[:3])
# patch 7's tags: functions with a store through an element-site holder, and base-translated functions whose struct initialiser stores a pointer
tags = collections.defaultdict(set)
for f in sorted(os.listdir(OUT + run + ".err")):
    for line in open(OUT + run + ".err/" + f, errors="replace"):
        m = re.match(r"G4LOG (\S+) (\S+) (elemholder|initstore)$", line.strip())
        if m: tags[m.group(3)].add(m.group(1))
eh = sorted(k for k in newt if k in tags["elemholder"])
print("== element-site holder stores:", len(eh), "of newly translated;", sum(1 for k in eh if rch(n, k)), "reaching;", collections.Counter(cls[k] for k in eh))
print("  ", eh)
ini = sorted(k for k in tags["initstore"] if b.get(k, {"tr": False})["tr"])
icl = {}
for fn in ini:
    worst = "no-store"
    for (f, g), ev in logs.items():
        if g == fn:
            c, h = classify(ev)
            if order.index(c) > order.index(worst): worst = c
    icl[fn] = worst
print("== base-translated functions with a pointer in a struct initialiser:", len(ini), collections.Counter(icl.values()))
print("   lost if an initialiser element is a store (readback):", [(k, "reaching" if rch(b, k) else "", "full" if full(b, k) else "") for k in ini if icl[k] == "readback"])
print("   newly translated with initstore:", collections.Counter(cls[k] for k in newt if k in tags["initstore"]))
