import re, os, sys
d = os.path.expanduser('~/g2r4/out/le_t1')
tree = os.path.expanduser('~/g2r4/x/sv_z/pk/t')
reason_pat = re.compile(sys.argv[1])
body_pat = re.compile(sys.argv[2]) if len(sys.argv) > 2 else None
show = int(sys.argv[3]) if len(sys.argv) > 3 else 6
seen = {}
for f in sorted(os.listdir(d)):
    for ln in open(os.path.join(d, f), encoding='utf-8', errors='replace'):
        m = re.match(r'^([A-Za-z_0-9]+): unsupported: (.*)$', ln.rstrip('\n'))
        if m and m.group(1) not in seen:
            seen[m.group(1)] = (m.group(2), f)
only = os.environ.get('ONLY')
sel = [(fn, r, f) for fn, (r, f) in seen.items() if reason_pat.search(r if only else r.split(';')[0]) and (not only or ';' not in r)]
print('functions with first reason matching:', len(sel))
hit = 0
shown = 0
nofile = 0
for fn, r, f in sel:
    base = f[:-4]
    path = None
    p1 = base.replace('_', '/', 1)
    p2 = p1.replace('_', '/', 1)
    for c in (base, p1, p2):
        if os.path.exists(os.path.join(tree, c)):
            path = os.path.join(tree, c)
            break
    if path is None:
        nofile += 1
        continue
    txt = open(path, encoding='utf-8', errors='replace').read().split('\n')
    start = None
    for i, l in enumerate(txt):
        if re.match(r'^[A-Za-z_][\w \t\*]*\b' + re.escape(fn) + r'\(', l) and not l.rstrip().endswith(';'):
            start = i
            break
    if start is None:
        nofile += 1
        continue
    end = start
    while end < len(txt) and not txt[end].startswith('}'):
        end += 1
    body = txt[start:end + 1]
    if body_pat is None:
        continue
    ms = [l for l in body if body_pat.search(l)]
    if ms:
        hit += 1
        if shown < show:
            shown += 1
            print('--', fn, os.path.relpath(path, tree), start + 1)
            for l in ms[:3]:
                print('   ', l.strip()[:150])
print('body matches:', hit, 'unlocated:', nofile)
