#!/usr/bin/env python3
# atkgen.py SEED N DIR BIN [BASEBIN]: random array-index loop programs; gcc oracle vs prover.  Exit 1 on a false proof.
import sys, os, random, re, subprocess

SEED = int(sys.argv[1]); N = int(sys.argv[2]); D = sys.argv[3]; BIN = sys.argv[4]
BASE = sys.argv[5] if len(sys.argv) > 5 else None
rnd = random.Random(SEED)
os.makedirs(D, exist_ok=True)

def atoms(scope):
    return ['0', '1', '2', '3', 'k', 'm'] + [v for v in scope]

def idx(scope, depth=0):
    """an index expression, masked into 0..7"""
    r = rnd.random()
    if r < 0.30:
        e = str(rnd.randint(0, 3))
    elif r < 0.55:
        e = rnd.choice(atoms(scope))
    elif r < 0.75:
        e = '%s + %d' % (rnd.choice(atoms(scope)), rnd.randint(-2, 2))
    elif r < 0.90 and depth < 1:
        e = 'a[%s]' % idx(scope, depth + 1)
    else:
        e = '%s - %s' % (rnd.choice(atoms(scope)), rnd.choice(atoms(scope)))
    return '((%s) & 7)' % e

def val(scope):
    r = rnd.random()
    if r < 0.4:
        return str(rnd.choice([0, 1, 2, 3]) if SEED % 2 == 0 else rnd.choice([0, 1, 1, 2, 3, 3]))
    if r < 0.6:
        return 'a[%s]' % idx(scope)
    if r < 0.8:
        return rnd.choice(atoms(scope))
    return '(%s & 3)' % rnd.choice(atoms(scope))

def cond(scope):
    r = rnd.random()
    if r < 0.5:
        return '%s %s %d' % (rnd.choice(['u', 'v', 'k', 'm'] + list(scope)), rnd.choice(['==', '<', '>', '!=']), rnd.randint(0, 3))
    if r < 0.8:
        return 'a[%s] %s %d' % (idx(scope), rnd.choice(['==', '!=']), rnd.randint(0, 2))
    return '%s' % rnd.choice(['k', 'm', 'u', 'v'])

def stmt(scope, lvl, out, ind, site):
    r = rnd.random()
    pad = '    ' * ind
    if r < 0.28:
        d = 'a[%s]' % idx(scope)
        if rnd.random() < 0.25:
            d = 'a[%s] - a[%s]' % (idx(scope), idx(scope))
        out.append(pad + 'r += 10 / (%s);' % d)
        site.append(len(out))
    elif r < 0.60:
        out.append(pad + 'a[%s] = %s;' % (idx(scope), val(scope)))
    elif r < 0.72:
        out.append(pad + '%s = %s;' % (rnd.choice(['u', 'v']), val(scope) if rnd.random() < 0.5 else '%s - %d' % (rnd.choice(['u', 'v', 'k']), rnd.randint(0, 2))))
    elif r < 0.84:
        out.append(pad + 'if (%s) {' % cond(scope))
        for _ in range(rnd.randint(1, 2)):
            stmt(scope, lvl + 1, out, ind + 1, site)
        if scope and rnd.random() < 0.3:
            out.append(pad + '    ' + rnd.choice(['break;', 'continue;']))
        out.append(pad + '}')
    elif r < 0.94 and lvl < 2:
        v = 'j' if lvl == 0 else 'l'
        out.append(pad + 'for (%s = 0; %s < %d; %s++) {' % (v, v, rnd.randint(1, 3), v))
        for _ in range(rnd.randint(1, 3)):
            stmt(scope + [v], lvl + 1, out, ind + 1, site)
        out.append(pad + '}')
    else:
        out.append(pad + '%s++;' % rnd.choice(['u', 'v']))

def func(i):
    out = []; site = []
    out.append('int f%d(int *a, long n, long k, long m)' % i)
    out.append('{')
    out.append('#pragma cereal requires $len(a) >= 8 && n >= 0 && n <= 3 && k >= 0 && k <= 3 && m >= 0 && m <= 3')
    out.append('    int r = 0; long i, j, l, u = %d, v = %d;' % (rnd.randint(0, 3), rnd.randint(0, 3)))
    if SEED % 2 == 1:
        for z in range(8):
            out.append('    a[%d] = %d;' % (z, rnd.randint(1, 3)))
    for _ in range(rnd.randint(0, 3)):
        out.append('    a[%s] = %d;' % (rnd.choice(['0', '1', '2', '3', 'k', 'm']), rnd.randint(0, 2)))
    for _ in range(rnd.randint(0, 2)):
        stmt([], 0, out, 1, site)
    for _ in range(rnd.randint(1, 2)):
        out.append('    for (i = 0; i < n; i++) {')
        for _ in range(rnd.randint(2, 5)):
            stmt(['i'], 1, out, 2, site)
        out.append('    }')
        if rnd.random() < 0.6:
            stmt([], 0, out, 1, site)
    out.append('    return r;')
    out.append('}')
    return out, site

src = ['void *memset(void *, int, unsigned long);']
osrc = ['#include <string.h>', '#include <setjmp.h>', 'extern int viol[]; extern int curf;', 'static long dv(int line, long e) { if (e == 0) { viol[line] = 1; return 1; } return e; }']
funcs = []
for i in range(N):
    out, site = func(i)
    # lines: record 1-based absolute lines
    base = len(src)
    # recompute site lines: out indices
    lines = [j for j, l in enumerate(out) if '10 / (' in l]
    for j in lines:
        pass
    funcs.append((out, lines, base))
    src.extend(out)
    osrc.extend([l.replace('10 / (', '10 / dv(%d, ' % (len(osrc) + 1 + k)) if '10 / (' in l else l for k, l in enumerate(out)])
# the oracle text must keep the same line numbers as the prover text: rebuild both with an identical header length
hdr_p = ['void *memset(void *, int, unsigned long);']
hdr_o = ['#include <string.h>', '#include <setjmp.h>', 'extern int viol[]; extern jmp_buf jb; static long dv(int line, long e) { if (e == 0) { viol[line] = 1; longjmp(jb, 1); } return e; }']
# pad the oracle header to the same line count
while len(hdr_o) < len(hdr_p):
    hdr_o.append('')
while len(hdr_p) < len(hdr_o):
    hdr_p.append('')
P = list(hdr_p); O = list(hdr_o)
sites = {}
for i, (out, lines, _) in enumerate(funcs):
    first = len(P) + 1
    for j, l in enumerate(out):
        P.append(l)
        ln = len(P)
        if '10 / (' in l:
            O.append(l.replace('10 / (', '10 / dv(%d, ' % ln))
            sites.setdefault(i, []).append(ln)
        else:
            O.append(l)
open(D + '/f.c', 'w').write('\n'.join(P) + '\n')
open(D + '/o.c', 'w').write('\n'.join(O) + '\n')
# harness
H = ['#include <setjmp.h>', 'jmp_buf jb;', '#include <stdio.h>', '#include <stdlib.h>', '#include <string.h>', 'int viol[100000];']
H.append('#include "o.c"')
H.append('typedef int (*fn)(int *, long, long, long);')
H.append('static fn F[] = {' + ','.join('f%d' % i for i in range(N)) + '};')
H.append('int main(int argc, char **argv) {')
H.append('  int full = argc > 1; srand(%d);' % SEED)
H.append('  for (int f = 0; f < %d; f++) {' % N)
H.append('    long cnt = full ? 4L*4*4*65536 : 40000;')
H.append('    for (long t = 0; t < cnt; t++) {')
H.append('      int a[8]; long n, k, m;')
H.append('      if (full) { long q = t; for (int z = 0; z < 8; z++) { a[z] = q & 3; q >>= 2; } n = q & 3; q >>= 2; k = q & 3; q >>= 2; m = q & 3; }')
H.append('      else { for (int z = 0; z < 8; z++) a[z] = rand() % 4; n = rand() % 4; k = rand() % 4; m = rand() % 4; }')
H.append('      if (!setjmp(jb)) F[f](a, n, k, m);')
H.append('    }')
H.append('  }')
H.append('  for (int i = 0; i < 100000; i++) if (viol[i]) printf("%d\\n", i);')
H.append('  return 0; }')
open(D + '/h.c', 'w').write('\n'.join(H) + '\n')
r = subprocess.run(['gcc', '-O1', '-w', '-I' + D, '-o', D + '/h', D + '/h.c'], capture_output=True, text=True)
if r.returncode:
    print(r.stderr[:2000]); sys.exit(2)

def viol(full):
    p = subprocess.run([D + '/h'] + (['full'] if full else []), capture_output=True, text=True, stdin=subprocess.DEVNULL)
    return set(int(x) for x in p.stdout.split())

V = viol(False)

env = dict(os.environ); env['CEREAL_PROVE_MEMO'] = ''
env['PATH'] = os.path.expanduser('~/tools/z3/usr/bin') + ':' + env['PATH']

def prove(b):
    p = subprocess.run([b, 'check', '--target=x86_64-linux-gnu', '--prove', 'f.c'], capture_output=True, text=True, cwd=D, env=env, stdin=subprocess.DEVNULL)
    txt = p.stdout + p.stderr
    open(D + '/out_%s.txt' % os.path.basename(b), 'w').write(txt)
    st = {}  # line -> list of proved bool, only divisor goals
    nfunc = len(re.findall(r'^f\d+: (?:\d+ proved|unsupported)', txt, re.M))
    for m in re.finditer(r'^\s+f\.c:(\d+):\d+\s+(proved|not proved)[^\n]*?divisor', txt, re.M):
        st.setdefault(int(m.group(1)), []).append(m.group(2) == 'proved')
    return st, nfunc

st, nf = prove(BIN)
bst = prove(BASE)[0] if BASE else {}
cands = [l for l, v in st.items() if all(v) and l not in V]
vfull = viol(True) if cands else V
bad = [l for l, v in st.items() if all(v) and l in vfull]
gained = [l for l, v in st.items() if all(v) and not (l in bst and all(bst[l]))]
nproved = sum(1 for v in st.values() if all(v))
print('seed %d funcs %d reported %d sites-proved %d sampled-violated %d fullviolated %d gained-vs-base %d FALSE PROOFS: %s' % (SEED, N, nf, nproved, len(V), len(vfull), len(gained), sorted(bad)))
sys.exit(1 if bad else (2 if nf < N else 0))
