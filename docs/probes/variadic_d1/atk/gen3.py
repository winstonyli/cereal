#!/usr/bin/env python3
# gen3.py SEED N DIR BIN [TARGET]: result-range fuzz.  Variadic/unprototyped callees of many result types; guarded divisions over
# casts, shifts and masks of the results; stubs return edge values of their type.  A SIGFPE in a fully proved function with no
# UBSan report before it is a false proof.
import sys, os, random, re, subprocess

SEED, N, D, BIN = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], sys.argv[4]
TARGET = sys.argv[5] if len(sys.argv) > 5 else 'x86_64-linux-gnu'
rnd = random.Random(SEED)
os.makedirs(D, exist_ok=True)

HDR = '''char vc(const char *f, ...);
signed char vsc(const char *f, ...);
unsigned char vuc(const char *f, ...);
short vs(const char *f, ...);
unsigned short vus(const char *f, ...);
int vi(const char *f, ...);
unsigned vu(const char *f, ...);
long vl(const char *f, ...);
unsigned long vul(const char *f, ...);
long long vll(const char *f, ...);
_Bool vb(const char *f, ...);
char uc_();
unsigned char uu_();
short us_();
unsigned short uus_();
int ui_();
unsigned uu32_();
_Bool ub_();
'''
VARS = [('c', 'char', 'vc("")'), ('sc', 'signed char', 'vsc("")'), ('uc', 'unsigned char', 'vuc("")'), ('h', 'short', 'vs("")'),
        ('us', 'unsigned short', 'vus("")'), ('i', 'int', 'vi("")'), ('u', 'unsigned', 'vu("")'), ('l', 'long', 'vl("")'),
        ('ul', 'unsigned long', 'vul("")'), ('ll', 'long long', 'vll("")'), ('b', '_Bool', 'vb("")'),
        ('uc2', 'char', 'uc_()'), ('uu2', 'unsigned char', 'uu_()'), ('us2', 'short', 'us_()'), ('uus2', 'unsigned short', 'uus_()'),
        ('ui2', 'int', 'ui_()'), ('uu322', 'unsigned', 'uu32_()'), ('ub2', '_Bool', 'ub_()')]
EDGES = [0, 1, -1, 2, 127, 128, -128, 255, 256, 32767, 32768, -32768, 65535, 65536, 2147483647]
CASTS = ['signed char', 'unsigned char', 'short', 'unsigned short', 'int', 'unsigned', 'long', 'unsigned long', 'char', '_Bool']


def term(vs):
    v = rnd.choice(vs)[0]
    r = rnd.random()
    if r < 0.4:
        return v
    return '(%s)%s' % (rnd.choice(CASTS), v)


def dexpr(vs):
    t = term(vs)
    r = rnd.random()
    k = rnd.choice(EDGES)
    if r < 0.2:
        return t
    if r < 0.4:
        return '(%s + %d)' % (t, k)
    if r < 0.5:
        return '(%s - %d)' % (t, k)
    if r < 0.6:
        return '(%s ^ %d)' % (t, k)
    if r < 0.7:
        return '(%s & %d)' % (t, k)
    if r < 0.8:
        return '(%s >> %d)' % (t, rnd.randint(0, 9))
    if r < 0.9:
        return '(%s | %d)' % (t, k)
    return '(%s - %s)' % (t, term(vs))


def guard(vs):
    r = rnd.random()
    v = term(vs)
    if r < 0.7:
        return '%s %s %d' % (v, rnd.choice(['==', '!=', '<', '<=', '>', '>=']), rnd.choice(EDGES))
    return '%s %s %s' % (v, rnd.choice(['==', '!=', '<', '<=', '>', '>=']), term(vs))


def func(k):
    vs = rnd.sample(VARS, rnd.randint(1, 4))
    L = ['int f%d(void)' % k, '{']
    for n, t, c in vs:
        L.append('    %s %s = %s;' % (t, n, c))
    g = guard(vs)
    d = dexpr(vs)
    form = rnd.random()
    if form < 0.6:
        L.append('    if (%s)\n        return 10 / (int)(%s);\n    return 0;' % (g, d))
    elif form < 0.8:
        L.append('    return 10 / (int)(%s);' % d)
    else:
        g2 = guard(vs)
        L.append('    if (%s && %s)\n        return 10 / (int)(%s);\n    return 0;' % (g, g2, d))
    L.append('}')
    return '\n'.join(L) + '\n'


src = HDR + ''.join(func(k) for k in range(N))
gen = os.path.join(D, 'gen.c')
open(gen, 'w').write(src)

stubs = r'''
#include <limits.h>
extern unsigned long long rs;
static long long edge(long long lo, long long hi)
{
    static const long long e[] = {0, 1, -1, 2, 127, 128, -128, 255, 256, 32767, 32768, -32768, 65535, 65536, 2147483647, -2147483648LL,
                                  4294967295LL, 4294967296LL, 9223372036854775807LL, -9223372036854775807LL - 1, 3, -2, 100, -100, 126, -127, 254, 129};
    for (;;) {
        rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
        long long v = e[(rs >> 33) % (sizeof e / sizeof *e)];
        if (v >= lo && v <= hi) return v;
        if ((rs >> 20) % 5 == 0) return lo + (long long)((rs >> 7) % 3);
    }
}
char vc(const char *f, ...) { return (char)edge(-128, 127); }
signed char vsc(const char *f, ...) { return (signed char)edge(-128, 127); }
unsigned char vuc(const char *f, ...) { return (unsigned char)edge(0, 255); }
short vs(const char *f, ...) { return (short)edge(-32768, 32767); }
unsigned short vus(const char *f, ...) { return (unsigned short)edge(0, 65535); }
int vi(const char *f, ...) { return (int)edge(-2147483648LL, 2147483647LL); }
unsigned vu(const char *f, ...) { return (unsigned)edge(0, 4294967295LL); }
long vl(const char *f, ...) { return (long)edge(-9223372036854775807LL - 1, 9223372036854775807LL); }
unsigned long vul(const char *f, ...) { return (unsigned long)edge(0, 9223372036854775807LL); }
long long vll(const char *f, ...) { return (long long)edge(-9223372036854775807LL - 1, 9223372036854775807LL); }
_Bool vb(const char *f, ...) { return edge(0, 1) != 0; }
char uc_() { return (char)edge(-128, 127); }
unsigned char uu_() { return (unsigned char)edge(0, 255); }
short us_() { return (short)edge(-32768, 32767); }
unsigned short uus_() { return (unsigned short)edge(0, 65535); }
int ui_() { return (int)edge(-2147483648LL, 2147483647LL); }
unsigned uu32_() { return (unsigned)edge(0, 4294967295LL); }
_Bool ub_() { return edge(0, 1) != 0; }
'''
open(os.path.join(D, 'stubs.c'), 'w').write(stubs)
main = r'''
#include <stdio.h>
#include <stdlib.h>
#include "gen.c"
unsigned long long rs;
int (*tab[])(void) = {TABLE};
int main(int argc, char **argv)
{
    int k = atoi(argv[1]);
    for (int seed = 1; seed <= 3000; seed++) {
        rs = seed * 7919ULL;
        fflush(stderr);
        tab[k]();
    }
    return 0;
}
'''.replace('TABLE', ', '.join('f%d' % k for k in range(N)))
open(os.path.join(D, 'main.c'), 'w').write(main)

env = dict(os.environ, CEREAL_PROVE_MEMO='')
r = subprocess.run([BIN, 'check', '--target=' + TARGET, '--prove', gen], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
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
cflags = ['-std=gnu17', '-O0', '-g', '-w', '-fsanitize=signed-integer-overflow,shift', '-fno-builtin']
if TARGET.startswith('aarch64'):
    cflags.append('-funsigned-char')
cc = subprocess.run(['gcc'] + cflags + ['-o', os.path.join(D, 'orc'), os.path.join(D, 'main.c'), os.path.join(D, 'stubs.c')],
                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, text=True)
if cc.returncode:
    print('gcc failed', cc.stdout[:800]); sys.exit(2)
bad, excused = [], 0
withgoals = [k for k in full if tot[k][0] > 0]
for k in withgoals:
    p = subprocess.run([os.path.join(D, 'orc'), str(k)], stdout=subprocess.PIPE, stderr=subprocess.PIPE, stdin=subprocess.DEVNULL,
                       text=True, timeout=120)
    if p.returncode != 0:
        if 'runtime error' in p.stderr:
            excused += 1
        else:
            bad.append((k, p.returncode))
print('seed %d: %d functions, %d fully proved with goals, %d unsupported, errors %d, ub-excused %d, FALSE PROOFS: %s' % (
    SEED, N, len(withgoals), sum(1 for v in tot.values() if v == 'UNSUP'), len(errs), excused, bad), flush=True)
