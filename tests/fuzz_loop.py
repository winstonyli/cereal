#!/usr/bin/env python3
# fuzz_loop.py: a loop-soundness generator for "cereal check --prove" with a Python-interpreter oracle (docs/PROVE_LOOP_ENTRY_PLAN.md, T2).
# usage: fuzz_loop.py BIN [N] [SEED] [WORKDIR]      one seed against the cereal binary BIN; default N 150: under a minute per seed (shape 4 the slowest, 48 s with BASE; the oracle uses up to 6 cores);
#        the first output line times the oracle and the prover.  Not in tests/run.sh: run seeds 1 to 40 at the close of a change to how --prove starts a
#        loop region (src/c/prove_run.c, prove_state.c), e.g.  for s in $(seq 1 40); do python3 -P tests/fuzz_loop.py ./cereal 150 $s /tmp/loop-w; done
#        (z3 on PATH or in ~/tools/z3/usr/bin).  Exit 1 when the seed finds a false proof, 2 when the prover cannot be run or reports on fewer
#        functions than were generated (a crash or a rejected f.c: nothing was tested), 0 otherwise.  Optional env BASE=<bin2>: also run
#        BIN2 on the same functions and report `gained G`, the sites BIN proves that BIN2 does not (the non-vacuity check: a change that makes
#        the prover stronger must gain sites), and `base false proofs B` (information only; never fails the run).
#        What to read: the last line is `seed N shape S name bin ... funcs F proved-sites P violated-sites V FALSE PROOFS: [..]`; the list
#        names each false proof as <function>:<line>:<goal label>.  WORKDIR/s<seed> keeps f.c (the functions), meta.json (the oracle's
#        verdicts: per function, [line, label, violated] per site) and out_bin.txt (the prover's report; out_base.txt for BASE) for a
#        minimised reproduction.
# The shape is SEED % 5; each shape is a family of random functions (u, v, w locals; x, y in -2..2; for-loops up to depth 3 with break,
# continue, early return and nested ifs) with the sites its goal label names:
#   0 calls    int arrays a and b, a pointer q into a, stores through all three, and calls ext(a) in loops (a call may change a);
#              sites r += 10 / (e): label "divisor"
#   1 gotos    no for: a flat run of statements with labels and conditional gotos (a loop by any back edge), an array a; label "divisor"
#   2 cells    a struct S { char *buf; } whose pointer cell is re-made (s->buf = mk(k)) or replaced (s->buf = t) in loops;
#              sites r += s->buf[e]: label "bounds read s->buf"
#   3 invs     array a, loops with `#pragma cereal invariant <conditions>`; sites: divisors and every invariant's two goals,
#              "invariant holds on entry" and "invariant preserved"
#   4 fields   shape 0 with b replaced by the fields su->a->x, su->a->y, su->b->x, su->b->y of a struct U { struct T *a, *b; }; su->a and
#              su->b may be the same object; label "divisor"
# Ground truth is the interpreter below, run over a grid of inputs per function (x, y, n, the arrays' contents, the length of the cell's
# buffer, whether su->a == su->b; a call sets a to random values, three tries per grid point).  A site is VIOLATED when some input makes the
# divisor 0, the read reach past the buffer, or the invariant fail.  A divisor or read is excused in a function where some invariant fails
# for some input (the prover may assume an invariant it cannot prove).  A FALSE PROOF is a site every goal of which, at its source line and
# with its label family, is proved (a line has several goals when the prover splits paths) that is VIOLATED.
import sys, os, random, json, itertools, re, subprocess, time, multiprocessing

BIN = os.path.abspath(sys.argv[1])
N = int(sys.argv[2]) if len(sys.argv) > 2 else 150
SEED = int(sys.argv[3]) if len(sys.argv) > 3 else 1
BASE = os.path.abspath(os.environ['BASE']) if os.environ.get('BASE') else None
W = '%s/s%d' % (sys.argv[4] if len(sys.argv) > 4 else '/tmp/fuzz_loop', SEED)

V = ['x', 'y', 'u', 'v', 'w']
LOC = ['u', 'v', 'w']
CMP = ['==', '!=', '<', '>', '<=', '>=']
OPS = {'==': lambda l, r: l == r, '!=': lambda l, r: l != r, '<': lambda l, r: l < r, '>': lambda l, r: l > r,
       '<=': lambda l, r: l <= r, '>=': lambda l, r: l >= r}
R5 = range(-2, 3)
P3 = list(itertools.product((0, 1, 2), repeat=3))
BN = ['su->a->x', 'su->a->y', 'su->b->x', 'su->b->y']
XY = 'x >= -2 && x <= 2 && y >= -2 && y <= 2 && '
DIVISOR, READ = 'divisor', 'bounds read s->buf'
# One entry per shape.  atoms: which of a[i], b[i], q[0] an expression may read; stores: the statements of the store slot; bref/bidx: how b is
# written and indexed; axes: the oracle's input grid (an absent key keeps its default in truth()).
SHAPES = [
    dict(name='calls', atoms='abq', stores=('ast', 'bst', 'qst', 'qset', 'call'), bref=lambda k: 'b[%s]' % k, bidx=lambda: aidx(),
         label=DIVISOR, loops=True, invs=False, q=True, goto=False,
         pre=['void ext(int *p);'], sig='int x, int y, int n, int *a, int *b',
         req='n >= 0 && n <= 3 && $len(a) >= 3 && $len(b) >= 3',
         axes=dict(x=R5, y=R5, n=(0, 1, 3), a=P3, b=list(itertools.product((0, 1), repeat=3)))),
    dict(name='gotos', atoms='a', stores=('ast',), label=DIVISOR, loops=False, invs=False, q=False, goto=True,
         pre=[], sig='int x, int y, int *a', req='$len(a) >= 3', axes=dict(x=R5, y=R5, a=P3)),
    dict(name='cells', atoms='', stores=('mk', 'mk', 'cp'), label=READ, loops=True, invs=False, q=False, goto=False,
         pre=['struct S { char *buf; long n; };', 'char *mk(long n);'], sig='int x, int y, int n, struct S *s, char *t',
         req='n >= 0 && n <= 3 && $len(s) >= 1 && $len(s->buf) >= 2 && $len(t) >= 3',
         axes=dict(x=R5, y=R5, n=(0, 1, 3), len=(2, 3, 4), tlen=(3, 4))),
    dict(name='invs', atoms='a', stores=('ast',), label=DIVISOR, loops=True, invs=True, q=False, goto=False,
         pre=[], sig='int x, int y, int n, int *a', req='n >= 0 && n <= 3 && $len(a) >= 3',
         axes=dict(x=R5, y=R5, n=(0, 1, 3), a=P3)),
    dict(name='fields', atoms='abq', stores=('ast', 'bst', 'qst', 'qset', 'call'), bref=lambda k: BN[k], bidx=lambda: rnd.randrange(4),
         label=DIVISOR, loops=True, invs=False, q=True, goto=False,
         pre=['struct T { int x; int y; };', 'struct U { struct T *a; struct T *b; };', 'void ext(int *p);'],
         sig='int x, int y, int n, int *a, struct U *su',
         req='n >= 0 && n <= 3 && $len(a) >= 3 && $len(su) >= 1 && $len(su->a) >= 1 && $len(su->b) >= 1',
         axes=dict(x=R5, y=R5, n=(0, 1, 3), a=P3, b=list(itertools.product((0, 1), repeat=4)), al=(0, 1))),
]
S = SHAPES[SEED % 5]
rnd = random.Random(SEED)

# ------------------------------------------------------------------ generator (tuples; ce/cc print them as C, ev/evc evaluate them)
SCOPE = []
nsites = [0]
nuid = [0]

def const(): return rnd.choice([-2, -1, 0, 1, 2, 3])
def aidx(): return rnd.choice(SCOPE) if SCOPE and rnd.random() < .5 else rnd.randrange(3)
def var(): return rnd.choice(V + SCOPE)
def atom():
    k = rnd.choice(S['atoms'])
    return ('a', aidx()) if k == 'a' else ('b', S['bidx']()) if k == 'b' else ('q',)
def expr():
    k = rnd.randrange(7)
    if k == 0: return ('c', const())
    if k == 2: return ('vc', var(), '+', rnd.choice([1, 2]))
    if k == 3: return ('vc', var(), '-', rnd.choice([1, 2]))
    if k == 4 and S['atoms']: return atom()
    if k == 5: return ('vv', var(), rnd.choice(['+', '-']), var())
    return ('v', var())
def cond():
    k = rnd.randrange(4)
    if k == 0: return ('vv', var(), rnd.choice(CMP), var())
    if k == 3 and S['label'] == DIVISOR: return ('zc', divisor())      # a zero test of a divisor: the guard the divisor sites need
    if k == 1 and S['atoms']:
        t = atom()
        return ('qc', rnd.choice(CMP), const()) if t[0] == 'q' else (t[0] + 'c', t[1], rnd.choice(CMP), const())
    return ('vc', var(), rnd.choice(CMP), const())
def invcond():          # an invariant may not read an array through a loop variable
    while True:
        c = cond()
        if not (c[0] == 'ac' and isinstance(c[1], str)) and c[0] != 'zc': return c
def divisor():
    k = rnd.randrange(6)
    if k == 0: return ('v', var())
    if k == 1: return ('vc', var(), '-', rnd.choice([0, 1, 2]))
    if k == 2 and S['atoms']: return atom()
    if k == 3: return ('vc', var(), '+', rnd.choice([1, 2]))
    if k == 4: return ('vv', var(), '-', var())
    return ('vc', var(), '-', rnd.choice([1, 2]))
def store():
    k = rnd.choice(S['stores'])
    return {'ast': lambda: ('ast', aidx(), expr()), 'bst': lambda: ('bst', S['bidx'](), expr()), 'qst': lambda: ('qst', expr()),
            'qset': lambda: ('qset', rnd.randrange(3)), 'call': lambda: ('call',), 'mk': lambda: ('mk', rnd.randrange(1, 5)),
            'cp': lambda: ('cp',)}[k]()
def stmts(depth, ld, n): return [stmt(depth, ld) for _ in range(n)]
def stmt(depth, ld):
    w = rnd.random()
    if w < 0.22: return ('asg', rnd.choice(LOC + ['x'] if rnd.random() < .2 else LOC), expr())
    if w < 0.30: return store()
    if w < 0.50:
        nsites[0] += 1
        return ('site', nsites[0], divisor() if S['label'] == DIVISOR else rnd.choice([rnd.randrange(4), rnd.randrange(4)] + SCOPE))
    if w < 0.62: return ('guard', cond())
    if w < 0.75: return ('if', cond(), stmts(depth + 1, ld, rnd.randrange(1, 3)), stmts(depth + 1, ld, rnd.randrange(0, 2)))
    if w < 0.83 and ld > 0: return (rnd.choice(['break', 'continue']), cond())
    if ld < 3 and depth < 5: return loop(depth, ld)
    return ('asg', rnd.choice(LOC), expr())
def loop(depth, ld):
    b = rnd.choice([('c', 0), ('c', 1), ('c', 2), ('c', 3), ('n',), ('n',)])
    SCOPE.append('i%d' % ld)
    invs = []
    if S['invs'] and rnd.random() < .6:
        invs = [invcond() for _ in range(rnd.randrange(1, 3))]
        if rnd.random() < .5: invs.append(('vc', 'i%d' % ld, '>=', 0))
    elif not S['invs'] and rnd.random() < .3: invs = [('vc', 'i%d' % ld, '>=', 0)]
    nuid[0] += 1
    uid = nuid[0]
    body = stmts(depth + 1, ld + 1, rnd.randrange(1, 4))
    SCOPE.pop()
    return ('for', ld, b, body, invs, uid)
def gen_goto():         # a flat program: labels placed among statements, conditional gotos to them
    nl = rnd.randrange(1, 4)
    n = rnd.randrange(7, 14)
    prog = []
    labs = list(range(nl)); rnd.shuffle(labs)
    pos = sorted(rnd.sample(range(n), nl))
    for i in range(n):
        prog += [('label', l) for p, l in zip(pos, labs) if p == i]
        w = rnd.random()
        if w < 0.25: prog.append(('asg', rnd.choice(LOC), expr()))
        elif w < 0.33: prog.append(('ast', aidx(), expr()))
        elif w < 0.50:
            nsites[0] += 1
            prog.append(('site', nsites[0], divisor()))
        elif w < 0.60: prog.append(('guard', cond()))
        elif w < 0.95: prog.append(('goto', cond(), rnd.randrange(nl)))
        else: prog.append(('asg', 'x', expr()))
    return prog

def ce(e):
    t = e[0]
    if t == 'c': return str(e[1])
    if t == 'v': return e[1]
    if t == 'vc': return '(%s %s %d)' % (e[1], e[2], e[3])
    if t == 'a': return 'a[%s]' % e[1]
    if t == 'b': return S['bref'](e[1])
    if t == 'q': return 'q[0]'
    return '(%s %s %s)' % (e[1], e[2], e[3])
def cc(c):
    t = c[0]
    if t == 'zc': return '%s == 0' % ce(c[1])
    if t == 'ac': return 'a[%s] %s %d' % (c[1], c[2], c[3])
    if t == 'bc': return '%s %s %d' % (S['bref'](c[1]), c[2], c[3])
    if t == 'qc': return 'q[0] %s %d' % (c[1], c[2])
    return '%s %s %s' % (c[1], c[2], c[3])

lines = []
def emit(s, ind, fn, sites, invline):
    p = '    ' * ind
    t = s[0]
    sub = lambda body, k: [emit(q, k, fn, sites, invline) for q in body]
    if t == 'label': lines.append('L%d: ;' % s[1])
    elif t == 'asg': lines.append('%s%s = %s;' % (p, s[1], ce(s[2])))
    elif t == 'ast': lines.append('%sa[%s] = %s;' % (p, s[1], ce(s[2])))
    elif t == 'bst': lines.append('%s%s = %s;' % (p, S['bref'](s[1]), ce(s[2])))
    elif t == 'qst': lines.append('%sq[0] = %s;' % (p, ce(s[1])))
    elif t == 'qset': lines.append('%sq = a + %d;' % (p, s[1]))
    elif t == 'call': lines.append('%sext(a);' % p)
    elif t == 'mk': lines.append('%ss->buf = mk(%d);' % (p, s[1]))
    elif t == 'cp': lines.append('%ss->buf = t;' % p)
    elif t == 'site':
        lines.append('%sr += 10 / (%s);' % (p, ce(s[2])) if S['label'] == DIVISOR else '%sr += s->buf[%s];' % (p, s[2]))
        sites[len(lines)] = s[1]
    elif t == 'guard': lines.append('%sif (%s) return r;' % (p, cc(s[1])))
    elif t == 'goto': lines.append('%sif (%s) goto L%d;' % (p, cc(s[1]), s[2]))
    elif t == 'if':
        lines.append('%sif (%s) {' % (p, cc(s[1])))
        sub(s[2], ind + 1)
        if s[3]:
            lines.append('%s} else {' % p)
            sub(s[3], ind + 1)
        lines.append('%s}' % p)
    elif t in ('break', 'continue'): lines.append('%sif (%s) %s;' % (p, cc(s[1]), t))
    elif t == 'for':
        i = 'i%d' % s[1]
        lines.append('%sfor (%s = 0; %s < %s; %s++) {' % (p, i, i, str(s[2][1]) if s[2][0] == 'c' else 'n', i))
        if s[4]:
            lines.append('%s#pragma cereal invariant %s' % (p, ' && '.join(cc(c) for c in s[4])))
            invline[len(lines)] = s[5]
        sub(s[3], ind + 1)
        lines.append('%s}' % p)

def gen_function(f):
    nsites[0] = 0
    fn = 'f%d_%d' % (SEED, f)
    init = {l: rnd.choice([('c', const()), ('v', 'x'), ('v', 'y'), ('c', const())]) for l in LOC}
    q = rnd.randrange(3) if S['q'] else None
    if S['goto']: body = gen_goto()
    else:
        body = stmts(0, 0, rnd.randrange(2, 6))
        if S['loops'] and S['label'] == DIVISOR and rnd.random() < .6:
            # the motif a loop region must keep: a zero test of d before a loop whose body divides by d and stores or calls
            d = divisor()
            nsites[0] += 1
            sid = nsites[0]
            lp = loop(0, 0)
            lp[3].insert(rnd.randrange(len(lp[3]) + 1), ('site', sid, d))
            lp[3].insert(rnd.randrange(len(lp[3]) + 1), store())
            body += [('guard', ('zc', d)), lp]
        if not any(s[0] == 'for' for s in body): body.append(loop(0, 0))   # at least one loop
    sites, invline = {}, {}
    lines.append('int %s(%s)' % (fn, S['sig']))
    lines.append('{')
    lines.append('#pragma cereal requires ' + XY + S['req'])
    lines.append('    int u = %s, v = %s, w = %s, r = 0%s;' % (tuple(ce(init[l]) for l in LOC) + (', i0, i1, i2' if S['loops'] else '',)))
    if q is not None: lines.append('    int *q = a + %d;' % q)
    for s in body: emit(s, 1, fn, sites, invline)
    lines.append('    return r;')
    lines.append('}')
    return fn, body, init, q, sites, invline

# ------------------------------------------------------------------ interpreter (the oracle); a site that fails is added to bad, an
# invariant that fails to ib as (entry|back, uid); the first failure ends the invariant checks of that run
class Stop(Exception): pass
class Brk(Exception): pass
class Cnt(Exception): pass
def sl(env, k): return env[k] if isinstance(k, str) else k
def bslot(env, k):      # su->a == su->b: field k >= 2 is field k - 2
    k = sl(env, k)
    return k - 2 if env['al'] and k >= 2 else k
def ev(e, env):
    t = e[0]
    if t == 'c': return e[1]
    if t == 'v': return env[e[1]]
    if t == 'vc': return env[e[1]] + e[3] if e[2] == '+' else env[e[1]] - e[3]
    if t == 'a': return env['a'][sl(env, e[1])]
    if t == 'b': return env['b'][bslot(env, e[1])]
    if t == 'q': return env['a'][env['q']]
    return env[e[1]] + env[e[3]] if e[2] == '+' else env[e[1]] - env[e[3]]
def evc(c, env):
    t = c[0]
    if t == 'zc': return ev(c[1], env) == 0
    if t == 'vv': l, r = env[c[1]], env[c[3]]
    elif t == 'ac': l, r = env['a'][sl(env, c[1])], c[3]
    elif t == 'bc': l, r = env['b'][bslot(env, c[1])], c[3]
    elif t == 'qc': l, r = env['a'][env['q']], c[2]
    else: l, r = env[c[1]], c[3]
    return OPS[c[1] if t == 'qc' else c[2]](l, r)
def run(body, env, bad):
    for s in body:
        t = s[0]
        if t == 'asg': env[s[1]] = ev(s[2], env)
        elif t == 'ast': env['a'][sl(env, s[1])] = ev(s[2], env)
        elif t == 'bst': env['b'][bslot(env, s[1])] = ev(s[2], env)
        elif t == 'qst': env['a'][env['q']] = ev(s[1], env)
        elif t == 'qset': env['q'] = s[1]
        elif t == 'call':
            for k in range(3): env['a'][k] = env['crnd'].choice((0, 1, 2))
        elif t == 'mk': env['len'] = s[1]
        elif t == 'cp': env['len'] = env['tlen']
        elif t == 'site':
            if S['label'] == DIVISOR:
                d = ev(s[2], env)
                if d == 0:
                    bad.add(s[1]); raise Stop()
                env['r'] += int(10 / d)
            elif sl(env, s[2]) >= env['len']:
                bad.add(s[1]); raise Stop()
        elif t == 'guard':
            if evc(s[1], env): raise Stop()
        elif t == 'if': run(s[2] if evc(s[1], env) else s[3], env, bad)
        elif t == 'break':
            if evc(s[1], env): raise Brk()
        elif t == 'continue':
            if evc(s[1], env): raise Cnt()
        elif t == 'for':
            b = s[2][1] if s[2][0] == 'c' else env['n']
            i = 0; first = True
            while True:
                env['i%d' % s[1]] = i
                if s[4] and env['ok'] and not all(evc(c, env) for c in s[4]):
                    env['ok'] = False; env['ib'].add(('entry' if first else 'back', s[5]))
                first = False
                if not i < b: break
                try: run(s[3], env, bad)
                except Cnt: pass
                except Brk: break
                i += 1
def run_goto(prog, env, bad):
    labels = {s[1]: i for i, s in enumerate(prog) if s[0] == 'label'}
    pc = 0; steps = 0
    while pc < len(prog) and steps < 400:
        steps += 1
        s = prog[pc]; t = s[0]; pc += 1
        if t == 'asg': env[s[1]] = ev(s[2], env)
        elif t == 'ast': env['a'][sl(env, s[1])] = ev(s[2], env)
        elif t == 'site':
            d = ev(s[2], env)
            if d == 0:
                bad.add(s[1]); return
            env['r'] += int(10 / d)
        elif t == 'guard':
            if evc(s[1], env): return
        elif t == 'goto':
            if evc(s[1], env): pc = labels[s[2]]
def hascall(body):
    return any(s[0] == 'call' or any(isinstance(p, list) and hascall(p) for p in s[1:]) for s in body)
def truth(job):
    body, init, q = job
    bad, ib = set(), set()
    reps = 3 if hascall(body) else 1
    names = list(S['axes'])
    for vals in itertools.product(*S['axes'].values()):
        g = dict(zip(names, vals))
        if g.get('al') and (g['b'][2] != g['b'][0] or g['b'][3] != g['b'][1]): continue
        for rep in range(reps):
            env = {'n': 0, 'a': [0, 0, 0], 'b': [0, 0, 0, 0], 'al': 0, 'len': 0, 'tlen': 0, 'r': 0, 'ok': True, 'ib': ib, 'i0': 0, 'i1': 0, 'i2': 0}
            env.update(g)
            env['a'] = list(env['a']); env['b'] = list(env['b'])
            env['crnd'] = random.Random(rep * 7919 + env['x'] * 31 + env['y'] + env['n'])
            if q is not None: env['q'] = q
            for k, v in init.items(): env[k] = ev(v, env)
            try: (run_goto if S['goto'] else run)(body, env, bad)
            except Stop: pass
    return bad, ib

# ------------------------------------------------------------------ comparator
def parse(path):            # function -> {unsup, goals: {(line, label): every goal at that line with that label is proved}}
    res = {}; cur = None
    for ln in open(path, errors='replace'):
        m = re.match(r'^(f\d+_\d+): (.*)', ln)
        if m:
            cur = m.group(1); res.setdefault(cur, {'goals': {}, 'unsup': False})
            if 'unsupported' in m.group(2) and 'proved' not in m.group(2): res[cur]['unsup'] = True
            continue
        m = re.match(r'^\s+\S+?:(\d+):\d+\s+(proved|not proved(?: \([^)]*\))?)\s+(.*)$', ln)
        if m and cur:
            k = (int(m.group(1)), m.group(3).strip())
            res[cur]['goals'][k] = res[cur]['goals'].get(k, True) and m.group(2) == 'proved'
    return res
def proved_sites(meta, rep):    # (function, line, label) -> violated, for each site the report proves
    out = {}
    for fn, sites in meta.items():
        if fn not in rep or rep[fn]['unsup']: continue
        g = rep[fn]['goals']
        for line, label, viol in sites:
            if any(l == line and lab.startswith(label) and ok for (l, lab), ok in g.items()): out[(fn, line, label)] = viol
    return out
def prove(binary, tag):
    env = dict(os.environ, CEREAL_PROVE_MEMO='', PATH=os.path.expanduser('~/tools/z3/usr/bin') + ':' + os.environ['PATH'])
    try:
        with open('%s/out_%s.txt' % (W, tag), 'w') as o:
            subprocess.run([binary, 'check', '--target=x86_64-linux-gnu', '--prove', W + '/f.c'], stdin=subprocess.DEVNULL, stdout=o,
                           stderr=subprocess.STDOUT, env=env)
    except OSError as e:
        print('fuzz_loop: cannot run %s: %s' % (binary, e))
        sys.exit(2)
    rep = parse('%s/out_%s.txt' % (W, tag))
    names = [fn for fn, *_ in fs]
    missing = [fn for fn in names if fn not in rep]
    if missing:                 # a crash, a rejected f.c or a wrong binary: nothing was tested, which must not read as a pass
        print('fuzz_loop: %s reported on %d of %d functions (first missing %s); see %s/out_%s.txt' % (binary, len(names) - len(missing), len(names), missing[0], W, tag))
        sys.exit(2)
    return rep

if __name__ == '__main__':
    os.makedirs(W, exist_ok=True)
    t0 = time.time()
    fs = [gen_function(f) for f in range(N)]
    open(W + '/f.c', 'w').write('\n'.join(S['pre'] + lines) + '\n')
    nl = len(S['pre'])
    with multiprocessing.Pool(min(6, len(os.sched_getaffinity(0)))) as pool:
        tr = pool.map(truth, [(body, init, q) for fn, body, init, q, sites, invline in fs])
    meta = {}
    for (fn, body, init, q, sites, invline), (bad, ib) in zip(fs, tr):
        site = [(ln + nl, S['label'], sid in bad and not ib) for ln, sid in sites.items()]
        for ln, uid in invline.items():
            site += [(ln + nl, lab, (kind, uid) in ib) for kind, lab in (('entry', 'invariant holds on entry'), ('back', 'invariant preserved'))]
        meta[fn] = site
    json.dump(meta, open(W + '/meta.json', 'w'))
    t1 = time.time()
    mine = proved_sites(meta, prove(BIN, 'bin'))
    t2 = time.time()
    fps = sorted('%s:%d:%s' % (fn, line, label) for (fn, line, label), viol in mine.items() if viol)
    extra = ''
    if BASE:
        theirs = proved_sites(meta, prove(BASE, 'base'))
        extra = ' gained %d base false proofs %d' % (len(set(mine) - set(theirs)), sum(theirs.values()))
    print('oracle %.0fs prover %.0fs%s' % (t1 - t0, t2 - t1, ' base %.0fs' % (time.time() - t2) if BASE else ''))
    print('seed %d shape %d %s bin %s funcs %d proved-sites %d violated-sites %d%s FALSE PROOFS: %s' % (
        SEED, SEED % 5, S['name'], BIN, len(meta), len(mine), sum(v for sites in meta.values() for _, _, v in sites), extra, fps))
    sys.exit(1 if fps else 0)
