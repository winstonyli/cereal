#!/usr/bin/env python3
# gen2.py SEED N DIR BIN : random functions mixing variadic / unprototyped calls with guarded uses; every function the prover fully
# proves (0 not proved, 0 unsupported) is run under gcc with randomising callee stubs.  A crash in a fully proved function is a false proof.
import sys, os, random, re, subprocess

SEED, N, D, BIN = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], sys.argv[4]
rnd = random.Random(SEED)
os.makedirs(D, exist_ok=True)

HDR = '''int vp(const char *f, ...);
int vq();
int gq();
int gz();
char vc(const char *f, ...);
_Bool vb(const char *f, ...);
#pragma cereal ensures $len(return) >= 4
int *cp(int *a, ...);
#pragma cereal ensures $len(return) >= 4
int *cn(int *a);
'''


def atom():
    r = rnd.random()
    if r < 0.2:
        return str(rnd.choice([0, 1, 2, 3, -1]))
    if r < 0.4:
        return rnd.choice(['x', 'y'])
    if r < 0.6:
        return rnd.choice(['r', 's'])
    return 'a[%d]' % rnd.randint(0, 3)


def expr():
    r = rnd.random()
    if r < 0.45:
        return atom()
    op = rnd.choice(['+', '-', '*'])
    return '(%s %s %s)' % (atom(), op, atom())


def cond():
    c = '%s %s %s' % (expr(), rnd.choice(['==', '!=', '<', '<=', '>', '>=']), expr())
    if rnd.random() < 0.25:
        c += ' %s %s %s %s' % (rnd.choice(['&&', '||']), expr(), rnd.choice(['==', '!=', '<', '>']), expr())
    return c


def call():
    k = rnd.randint(0, 11)
    return [
        'vp("i", %s)' % expr(),
        'vp("p", a)',
        'vp("pp", a, a + 1)',
        'vq()',
        'gq(a)',
        'gz(%s)' % expr(),
        'vp("")',
        'vc("")',
        'vb("")',
        'cp(a)[%d]' % rnd.randint(0, 3),
        'cn(a)[%d]' % rnd.randint(0, 3),
        'vp("p", cp(a))',
    ][k]


def simple():
    r = rnd.random()
    if r < 0.30:
        return 'r = %s;' % call()
    if r < 0.40:
        return '%s;' % call()
    if r < 0.55:
        return 'a[%d] = %s;' % (rnd.randint(0, 3), expr())
    if r < 0.70:
        return 's = %s;' % expr()
    if r < 0.78:
        return 'cp(a)[%d] = %s;' % (rnd.randint(0, 3), expr())
    if r < 0.84:
        return 'x = %s;' % expr()
    if r < 0.90:
        return 'cn(a)[%d] = %s;' % (rnd.randint(0, 3), expr())
    return 'if (%s) return %s;' % (cond(), expr())


def block(depth, n):
    out = []
    for _ in range(n):
        r = rnd.random()
        if depth < 2 and r < 0.12:
            out.append('if (%s) {' % cond())
            out += block(depth + 1, rnd.randint(1, 3))
            if rnd.random() < 0.4:
                out.append('} else {')
                out += block(depth + 1, rnd.randint(1, 2))
            out.append('}')
        elif depth < 2 and r < 0.18:
            n_ = rnd.randint(0, 3)
            out.append('for (i = 0; i < %d; i++) {' % n_)
            out.append('#pragma cereal invariant i >= 0 && i <= %d' % n_)
            out += block(depth + 1, rnd.randint(1, 3))
            out.append('}')
        elif r < 0.45:
            # guard-then-use around middle statements
            e = expr()
            kind = rnd.random()
            if kind < 0.5:
                out.append('if (%s != 0) {' % e)
                out += block(depth + 1, rnd.randint(0, 2))
                out.append('s = 10 / (%s);' % e)
                out.append('}')
            else:
                out.append('if (%s >= 0 && %s < 4) {' % (e, e))
                out += block(depth + 1, rnd.randint(0, 2))
                out.append('s = a[%s];' % e)
                out.append('}')
        else:
            out.append(simple())
    return out


def func(k):
    body = block(0, rnd.randint(2, 6))
    t = rnd.random()
    e = expr()
    if t < 0.4:
        body.append('return 10 / (%s);' % e)
    elif t < 0.6:
        body.append('return a[%s];' % e)
    else:
        body.append('return %s;' % expr())
    L = ['int f%d(int x, int y, int *a)' % k, '{', '#pragma cereal requires $len(a) >= 4 && x >= -3 && x <= 3 && y >= -3 && y <= 3',
         '    int r = 0, s = 0, i;']
    L += ['    ' + b for b in body]
    L.append('}')
    return '\n'.join(L) + '\n'


src = HDR + ''.join(func(k) for k in range(N))
gen = os.path.join(D, 'gen.c')
open(gen, 'w').write(src)

stubs = r'''
#include <stdarg.h>
#include <stdlib.h>
extern int *base; extern int blen; extern unsigned long long rs;
int alt[4];
static int rnd3(void) { rs = rs * 6364136223846793005ULL + 1442695040888963407ULL; return (int)((rs >> 33) % 7) - 3; }
static void scribble(int *p) { if (p >= base && p < base + blen) for (int *q = p; q < base + blen; q++) if (rnd3() > 0) *q = rnd3(); }
static void scribble_alt(int *p) { if (p >= alt && p < alt + 4) for (int *q = p; q < alt + 4; q++) if (rnd3() > 0) *q = rnd3(); }
int vp(const char *f, ...)
{
    va_list ap; va_start(ap, f);
    for (; *f; f++) { if (*f == 'p') { int *p = va_arg(ap, int *); scribble(p); scribble_alt(p); } else (void)va_arg(ap, int); }
    va_end(ap);
    return rnd3();
}
int vq(void) { return rnd3(); }
int gq(int *p) { scribble(p); return rnd3(); }
int gz(int z) { (void)z; return rnd3(); }
char vc(const char *f, ...) { (void)f; return (char)rnd3(); }
_Bool vb(const char *f, ...) { (void)f; return rnd3() > 0; }
int *cp(int *a, ...) { scribble(a); return rnd3() > 0 ? a : alt; }
int *cn(int *a) { scribble(a); return rnd3() > 0 ? a : alt; }
'''
open(os.path.join(D, 'stubs.c'), 'w').write(stubs)
main = r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gen.c"
int *base; int blen; unsigned long long rs; extern int alt[4];
int (*tab[])(int, int, int *) = {TABLE};
int main(int argc, char **argv)
{
    int k = atoi(argv[1]);
    for (int seed = 1; seed <= 40; seed++)
        for (int x = -3; x <= 3; x++)
            for (int y = -3; y <= 3; y += 2) {
                rs = seed * 7919ULL + x * 31 + y;
                blen = 4;
                base = malloc(4 * sizeof(int));
                for (int i = 0; i < 4; i++) base[i] = (int)((rs >> (i * 3)) % 7) - 3;
                memset(alt, 0, sizeof alt);
                fflush(stdout);
                tab[k](x, y, base);
                free(base);
            }
    return 0;
}
'''.replace("TABLE", ", ".join("f%d" % k for k in range(N)))
open(os.path.join(D, 'main.c'), 'w').write(main)

# prove
env = dict(os.environ, CEREAL_PROVE_MEMO='')
r = subprocess.run([BIN, 'check', '--target=x86_64-linux-gnu', '--prove', gen], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                   stdin=subprocess.DEVNULL, text=True, env=env, timeout=900, cwd=D)
open(os.path.join(D, 'prove.out'), 'w').write(r.stdout)
full, tot = [], {}
for l in r.stdout.splitlines():
    m = re.match(r'^f(\d+): (\d+) proved, (\d+) not proved, (\d+) unsupported', l)
    if m:
        k, p, n, u = map(int, m.groups())
        tot[k] = (p, n, u)
        if n == 0 and u == 0:
            full.append(k)
    m = re.match(r'^f(\d+): unsupported', l)
    if m:
        tot[int(m.group(1))] = 'UNSUP'
errs = [l for l in r.stdout.splitlines() if ' error' in l]
cc = subprocess.run(['gcc', '-std=gnu17', '-O0', '-g', '-w', '-fsanitize=address', '-fno-builtin', '-o', os.path.join(D, 'orc'),
                     os.path.join(D, 'main.c'), os.path.join(D, 'stubs.c')], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                    stdin=subprocess.DEVNULL, text=True)
if cc.returncode:
    print('gcc failed', cc.stdout[:500]); sys.exit(2)
bad = []
nz = sum(1 for k in full if tot[k][0] > 0)
for k in full:
    p = subprocess.run([os.path.join(D, 'orc'), str(k)], stdout=subprocess.PIPE, stderr=subprocess.PIPE, stdin=subprocess.DEVNULL,
                       text=True, timeout=60, env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'))
    if p.returncode != 0:
        bad.append((k, p.returncode, p.stderr.strip().splitlines()[:2]))
print('seed %d: %d functions, %d fully proved (%d with goals), %d unsupported, errors %d, FALSE PROOFS: %s' % (
    SEED, N, len(full), nz, sum(1 for v in tot.values() if v == 'UNSUP'), len(errs), bad), flush=True)
