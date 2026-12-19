#!/usr/bin/env python3
# variants.py BIN SRCDIR OUTDIR : metamorphic test.  For each tests/prove/*.c, make V1 (every body-less contract-free prototype gets
# a trailing ", ...") and V2 (promotion-stable prototypes become unprototyped "()").  Run BIN --prove on the original and each variant;
# per-function "N proved, M not proved, K unsupported" lines must be identical.  Print every difference.
import sys, os, re, subprocess, glob

BIN, SRC, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
os.makedirs(OUT, exist_ok=True)
PROTO = re.compile(r'^([A-Za-z_][A-Za-z_0-9 \*]*[ \*])([A-Za-z_0-9]+)\(([^;{)]*)\);\s*$')
STABLE = re.compile(r'^\s*(const\s+)?(unsigned\s+)?(int|long|void)\s*$')


def variant(lines, kind):
    out, n = [], 0
    for i, l in enumerate(lines):
        m = PROTO.match(l)
        prev = lines[i - 1].strip() if i else ''
        if m and not prev.startswith('#pragma') and not l.startswith(('typedef', 'static', 'extern')):
            ps = m.group(3).strip()
            if kind == 1 and ps and ps != 'void':
                l = '%s%s(%s, ...);\n' % (m.group(1), m.group(2), ps)
                n += 1
            elif kind == 2:
                parts = [p.strip() for p in ps.split(',')] if ps else []
                ok = all('*' in p or STABLE.match(p) for p in parts)
                if ok and parts and ps != 'void':
                    l = '%s%s();\n' % (m.group(1), m.group(2))
                    n += 1
                elif ps == 'void':
                    l = '%s%s();\n' % (m.group(1), m.group(2))
                    n += 1
        out.append(l)
    return out, n


def run(path):
    env = dict(os.environ, CEREAL_PROVE_MEMO='')
    r = subprocess.run(['taskset', '-c', '0-5', 'nice', '-n', '10', BIN, 'check', '--target=x86_64-linux-gnu', '--prove', path],
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, text=True, env=env, timeout=600,
                       cwd=os.path.dirname(path))
    res = {}
    for l in r.stdout.splitlines():
        m = re.match(r'^(\w+): (\d+ proved, \d+ not proved, \d+ unsupported)', l)
        if m:
            res[m.group(1)] = m.group(2)
        m = re.match(r'^(\w+): unsupported', l)
        if m:
            res[m.group(1)] = 'UNSUP'
    err = [l for l in r.stdout.splitlines() if ' error' in l or 'unit ' in l]
    return res, err


files = sorted(glob.glob(os.path.join(SRC, '*.c')))
if len(sys.argv) > 4:
    files = [f for f in files if re.search(sys.argv[4], f)]
tot = 0
for f in files:
    lines = open(f).readlines()
    base = os.path.basename(f)
    orig = None
    for kind in (1, 2):
        v, n = variant(lines, kind)
        if n == 0:
            continue
        if orig is None:
            orig = run(f)
        p = os.path.join(OUT, 'v%d_%s' % (kind, base))
        open(p, 'w').writelines(v)
        res, err = run(p)
        tot += 1
        diffs = [(k, orig[0].get(k), res.get(k)) for k in sorted(set(orig[0]) | set(res)) if orig[0].get(k) != res.get(k)]
        newerr = [e for e in err if e not in orig[1]]
        print('%s v%d (%d protos): %d functions, %d diffs%s' % (base, kind, n, len(orig[0]), len(diffs),
              ' ERR' if newerr else ''), flush=True)
        for d in diffs:
            print('   DIFF %s: orig=%s variant=%s' % d, flush=True)
        for e in newerr[:3]:
            print('   ERRLINE', e[:200], flush=True)
print('variants run:', tot)
