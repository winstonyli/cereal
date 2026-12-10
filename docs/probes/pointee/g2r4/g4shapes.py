# usage: g4shapes.py <run> : newly translated+reaching functions of out/<run> vs out/base, with the lifted-source shape from the G4LOG lines in out/<run>.err
import sys, re, os, collections, random
src = open("/home/winstonyli/proto-runs/cmp.py").read().split("b = parse")[0]
exec(src)
OUT = os.path.expanduser("~/g2r4/out/"); BASE = os.path.expanduser("~/g2r4/base/")
run = sys.argv[1]
def uni(d):
    p = parse(d); u = {}
    for (f, fn), v in sorted(p.items()):
        if fn not in u or (v["tr"] and not u[fn]["tr"]): u[fn] = dict(v, file=f)
    return u
b, n = uni(OUT + "base"), uni(OUT + run)
newr = sorted(k for k in n if n[k]["tr"] and n[k]["goals"] and not (b.get(k, {"tr": False})["tr"] and b[k]["goals"]))
newt = sorted(k for k in n if n[k]["tr"] and not b.get(k, {"tr": False})["tr"])
logs = collections.defaultdict(set)
for f in os.listdir(OUT + run + ".err"):
    for line in open(OUT + run + ".err/" + f, errors="replace"):
        m = re.match(r"G4LOG (\S+) (\S+) (\S+)$", line.strip())
        if m: logs[m.group(1)].add((m.group(2), m.group(3)))
def lines(fn): return sorted(logs[fn])
shape_of = {}
for fn in newt:
    shape_of[fn] = sorted(set(t for _, t in logs[fn]))
def src_line(loc, tag):
    mm = re.match(r"(.*):(\d+)$", loc)
    if not mm: return "?"
    path = BASE + mm.group(1) if not mm.group(1).startswith("/") else mm.group(1)
    try: return open(path, errors="replace").read().split("\n")[int(mm.group(2)) - 1].strip()
    except Exception: return "?"
print("newly translated", len(newt), "newly reaching", len(newr))
print("\n== shape tally over newly REACHING functions (a function counts once per distinct shape tag it logged; 'none' = no lifted site logged)")
c = collections.Counter(); cs = collections.Counter()
for fn in newr:
    tags = shape_of[fn]
    cs[tuple(tags) if tags else ("none",)] += 1
    for t in (tags or ["none"]): c[t] += 1
for t, k in c.most_common(): print("%4d  %s" % (k, t))
print("\n== by exact combination of tags (newly reaching)")
for t, k in cs.most_common(): print("%4d  %s" % (k, ", ".join(t)))
print("\n== per-tag group, newly translated (all) for reference")
c2 = collections.Counter(t for fn in newt for t in (shape_of[fn] or ["none"]))
for t, k in c2.most_common(): print("%4d  %s" % (k, t))
# examples: round-robin over primary store shape
def primary(fn):
    tags = shape_of[fn]
    st = [t for t in tags if t.startswith("store:")]
    return st[0] if st else (tags[0] if tags else "none")
groups = collections.defaultdict(list)
for fn in newr: groups[primary(fn)].append(fn)
random.seed(4)
picked = []
keys = sorted(groups, key=lambda k: -len(groups[k]))
while len(picked) < 15 and any(groups[k] for k in keys):
    for k in keys:
        if groups[k] and len(picked) < 15: picked.append(groups[k].pop(0))
print("\n== 15 examples (file, function, lifted source line(s))")
for fn in picked:
    print("%s  %s   [%s]" % (n[fn]["file"].replace("_", "/", 1) if False else n[fn]["file"], fn, ", ".join(shape_of[fn])))
    for loc, tag in lines(fn):
        if tag.startswith("store:") or tag.startswith("nullwrite"):
            print("      %s  %s    <- %s" % (loc, src_line(loc, tag), tag))
    if not any(t.startswith("store:") or t.startswith("nullwrite") for _, t in logs[fn]):
        print("      (no store site: a T** is read, e.g. argv[i] / *pp)  pp tags:", sorted(set(t for _, t in logs[fn])))
