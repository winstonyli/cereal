import re, os, sys, glob
root = sys.argv[1]
lines = open(os.path.join(root, 'PARKED.md'), encoding='utf-8').read().split('\n')
runs = '/mnt/c/Users/Winston Li/AppData/Local/claude-runs/cereal'
home = os.path.expanduser('~')
bad = []
for i, ln in enumerate(lines, 1):
    if i < 312 or not ln.startswith('|') or ln.startswith('|---') or ln.startswith('| What'):
        continue
    title = ln.split('|')[1].strip()[:60]
    toks = re.findall(r'`([^`]+)`', ln)
    for t in toks:
        t0 = t.strip()
        m = re.match(r'^((?:docs|tests|src|bench|tools)/[A-Za-z0-9_./*-]+)', t0)
        if m:
            p = m.group(1).rstrip('.,;:')
            if '*' in p:
                ok = bool(glob.glob(os.path.join(root, p)))
            else:
                ok = os.path.exists(os.path.join(root, p))
            if not ok:
                bad.append((i, title, 'REPO', p))
            continue
        m = re.match(r'^(~/[A-Za-z0-9_./-]+)', t0)
        if m:
            p = os.path.expanduser(m.group(1)).rstrip('.,;:')
            if not os.path.exists(p):
                bad.append((i, title, 'WSL', m.group(1)))
            continue
        m = re.match(r'^(20\d\d-\d\d-\d\d-[A-Za-z0-9_-]+)(/.*)?$', t0)
        if m:
            p = os.path.join(runs, m.group(1))
            if not os.path.exists(p):
                bad.append((i, title, 'RUN', t0))
            continue
        m = re.match(r'^([a-z_0-9]+\.[ch])(:\d+)?$', t0)
        if m:
            g = glob.glob(os.path.join(root, 'src', '**', m.group(1)), recursive=True) + glob.glob(os.path.join(root, 'tests', '**', m.group(1)), recursive=True)
            if not g:
                bad.append((i, title, 'FILE', t0))
for b in bad:
    print(*b, sep=' | ')
print(len(bad))
