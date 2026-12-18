import re, sys, glob, os, collections
base = os.path.expanduser("~/g2r4/base")
files = [l.strip() for l in open(os.path.expanduser("~/g2r4/files.txt"))]
# pointer-typed field names, from declarations anywhere in src
ptrf = collections.defaultdict(set); intf = collections.defaultdict(set)
alltext = {}
for f in glob.glob(base + "/src/**/*.[ch]", recursive=True):
    alltext[f] = open(f, errors="replace").read()
for t in alltext.values():
    for m in re.finditer(r"^\s+(?:const\s+|struct\s+|unsigned\s+|volatile\s+)*[A-Za-z_]\w*[\s]+(\**)\s*(\w+)\s*(\[[^\]]*\])?;", t, re.M):
        (ptrf if m.group(1) else intf)[m.group(2)].add(1)
fld = r"((?:\w+(?:->|\.))+(\w+))"
pats = [re.compile(fld + r"\s*(\+\+|--)"), re.compile(r"(\+\+|--)\s*" + fld), re.compile(fld + r"\s*[-+]=\s*[^=]"),
        re.compile(fld + r"\s*=\s*\(?\s*(?:\(\w[\w\s\*]*\)\s*)?\(?\s*\1\s*[-+]")]
out = []
for fn_ in files:
    if not os.path.exists(os.path.join(base, fn_)): continue
    t = open(os.path.join(base, fn_), errors="replace").read()
    lines = t.split("\n")
    cur = None
    for i, l in enumerate(lines):
        m = re.match(r"^(?:static\s+|inline\s+)*[A-Za-z_][\w\s\*]*?\b(\w+)\(", l)
        if m and not l.startswith(("#", " ", "\t")) and not l.rstrip().endswith(";"): cur = m.group(1)
        if l.lstrip().startswith(("*", "/*", "//")): continue
        for p in pats:
            for mm in p.finditer(l):
                name = [g for g in mm.groups() if g and re.fullmatch(r"\w+", g) and g not in ("++","--")]
                f = None
                for g in mm.groups():
                    if g and "->" in g or (g and "." in g): f = g
                field = (f or "").split("->")[-1].split(".")[-1]
                ispt = field in ptrf and field not in intf
                mixed = field in ptrf and field in intf
                out.append((fn_, cur, i + 1, "PTR" if ispt else ("MIX" if mixed else "int"), l.strip()))
seen = set()
for o in out:
    print("\t".join(map(str, o)))
