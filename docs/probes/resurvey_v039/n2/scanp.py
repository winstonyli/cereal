import re, os, sys, collections
src = open("/home/winstonyli/proto-runs/cmp.py").read().split("b = parse")[0]
exec(src)
P = parse(sys.argv[1])
base = os.path.expanduser("~/g2r4/base")
files = [l.strip() for l in open(os.path.expanduser("~/g2r4/files.txt"))]
res = []
for fn_ in files:
    path = os.path.join(base, fn_)
    if not os.path.exists(path): continue
    t = open(path, errors="replace").read()
    for m in re.finditer(r"^(?:static\s+|inline\s+|const\s+)*[A-Za-z_][\w\s\*]*?\b(\w+)\(([^)]*)\)\s*\n?\{", t, re.M):
        name, params = m.group(1), m.group(2)
        pn = re.findall(r"\*\s*(?:const\s+)?(\w+)\s*(?:,|$)", params + ",")
        pn = [p for p in pn if p not in ("const",)]
        start = m.end(); end = t.find("\n}\n", start)
        body = t[start:end if end > 0 else len(t)]
        for p in set(pn):
            mm = re.search(r"(?<![\w>.])" + p + r"\s*(\+\+|--|[-+]=)|(\+\+|--)\s*" + p + r"\b(?!\s*(?:->|\.|\[))|(?<![\w>.])" + p + r"\s*=\s*\(?\s*(?:\([^)]*\)\s*)?" + p + r"\s*[-+]", body)
            if mm:
                key = (os.path.basename(fn_ if False else "src_" + fn_[4:].replace("/", "_") + ".txt"), name)
                key = ("src_" + fn_[4:].replace("/", "_") + ".txt", name)
                v = P.get(key)
                res.append((fn_, name, p, mm.group(0), "NA" if v is None else ("TR" if v["tr"] else "REF: " + v["why"][:140])))
for r in res: print("\t".join(r))
