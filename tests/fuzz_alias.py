#!/usr/bin/env python3
# fuzz_alias.py: an alias-aware soundness generator for "cereal check --prove" with a gcc oracle (docs/PROVE_STRUCT_COPY_PLAN.md, T2).
# usage: fuzz_alias.py BIN [NBODIES] [SEED] [WORKDIR]      one seed against the cereal binary BIN; about 5 minutes (NBODIES 40: 230 to 400
#        functions).  Not in tests/run.sh: run seeds 1 to 32 at the close of a change to src/c/prove_split.c or to how --prove treats a record
#        store, e.g.  for s in $(seq 1 8); do python3 -P tests/fuzz_alias.py ./cereal 40 $s /tmp/alias-w; done   (z3 on PATH or in
#        ~/tools/z3/usr/bin; gcc with ASan and UBSan).  Exit 1 when the seed finds a false proof, 0 otherwise.
#        What to read: the second line is `seed N bin funcs F refused R notproved U proved P (...) FALSE PROOFS: [..]`; the list names each
#        false proof as V<body>_<n>[classes] (D distinct, P parameter overlap, M pointer-member aliasing of one integer width, m pointer-member
#        aliasing seen through another view, X exactly-sized arrays).  WORKDIR/
#        s<seed> keeps f.c (the functions), d.c (the driver) and out_<bin>.txt (the prover's report) for a minimised reproduction.
#        A FALSE PROOF is defined below: a function the prover proves in full that the gcc driver shows returning something other than 1.
# Call-result bodies (docs/PROVE_STRUCT_COPY_PLAN.md, C1; env ALIAS_NC, default NB/2, more bodies after the NB): a record-returning callee's
# result stored to a destination or a declared local, in the shapes cstmt() lists (the callee given the destination's own address, the
# declared local's own address, a destination whose address reads what the callee writes, an argument that increments, a loop).  The
# callees' bodies (callees()) exist only in the gcc driver and satisfy their contracts (PROTOS, what the prover sees).  Where C leaves the
# order of the callee and the destination's operands open, the driver runs the statement three ways (expand(): as written, call first,
# destination's address first) and a claim any of them violates is false.  The summary line counts the call-result functions proved.
# Result-pointer bodies (env ALIAS_NR, default NB/2, after the call-result bodies): a callee returns a pointer (gi: an int *, gr: a record *)
# that the driver points, at random per call, at its argument, into the caller's arrays (d, s, e, ip, jp) or at an object of its own; the
# prover sees only `ensures $len(return) >= 1`, so a proof must hold wherever the result lies (pstmt(): loads, stores and record copies
# through it, and stores to its pointer members; for a type with a nested record, gn returns a pointer to one, which may be a member of
# the caller's records).  A call result may be any object, so where it lies is never an excuse: a violation in class D, M or X is a false
# proof as for any other body.  They draw from a random stream of their own, so the bodies and claims before them are what they were
# without them.  The summary counts them too.  Cross-store bodies (env ALIAS_NX, after those; see xsbody()) are counted the same way.
# Variadic-call bodies (env ALIAS_NV, default NB/5, last of all, a stream of their own; see VAN): an extern variadic and an unprototyped
# extern called with pointers into the arrays; the driver's definitions write through the arguments the seed's mode picks.  The summary
# gives their functions, call sites, decided and proved counts.
# Every seed picks one record type (integer and pointer members, nested records).  Each of nbodies bodies is run through a gcc harness on
# random states to find which member comparisons hold after the body (true claims) and which do not (false twins); each body is then emitted
# as up to 4 functions V<n>_<c> with an "ensures return == 1" claim, and the prover runs on each tree.
# Ground truth is a gcc -fsanitize=address,undefined driver that calls every function in three alias CLASSES:
#   D  distinct: d, s, e, ip, jp are distinct arrays, every pointer member has its own buffer (elements of one array still alias via i, j)
#   P  parameter overlap: d, s, e are the same array at equal or different offsets, ip and jp point into records or at each other
#      (the banner always states "pointer parameters are distinct allocations", so a violation here is excused)
#   M  pointer-member aliasing that makes two integer accesses of the SAME width reach the same aligned bytes ("M-same"): two pointer members
#      equal, a pointer member at an int member of a record, at ip or jp, at the first int member of a record (the pointee is an int, so
#      is every access)
#   m  pointer-member aliasing seen only through another view ("M-mixed"): a pointer member at its own record (a store through it can
#      overwrite a pointer cell), at a pointer cell of a record, at a member of another width (long y), and, in a function whose body
#      stores or loads a pointer through (int **)ip or jp, at ip or jp (the same bytes read as an int and as a pointer); a function whose
#      body casts a pointer cell to (int **)& has its M-same scenarios run as class m.  A scenario that cannot be classified statically is
#      class m.  The sanitizer aborting in class m counts as a class m violation (not as a driver failure).
#   X  exactly-sized arrays
#      the prover still assumes (the banner prints "objects and arrays held by pointer fields") that a call does not re-point a pointer
#      field, that a pointer field is changed only by a store through its own struct type, and that one memory is not accessed as integers
#      of two widths: so class m is excused when the banner prints it.  Same-width aliasing is modelled and is never excused.
# A FALSE PROOF is a function the tree proves fully (every goal proved) and that returns != 1 in class D, M (M-same) or X, or in class m when
# that tree printed no pointer-field assumption for the function.  Class P and printed-m violations of proved functions are counted as
# "excused".
# `requires` pins (d->p != s->p ...) filter the driver's calls exactly.
import random, subprocess, sys, re, os
import tempfile
HOME = os.path.expanduser("~")
BIN = os.path.abspath(sys.argv[1])
NB = int(sys.argv[2]) if len(sys.argv) > 2 else 40
seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
BASE = os.path.abspath(sys.argv[4]) if len(sys.argv) > 4 else tempfile.mkdtemp()
W = "%s/s%d" % (BASE, seed)
os.makedirs(W, exist_ok=True)
random.seed(seed * 7919 + 13)
R = random.random; C = random.choice
TYPES = [
    ("Z1", "struct Z1 { int x; long y; short z; };\n", [], ["x", "y", "z"]),
    ("P1", "struct P1 { int *p; int x; long y; };\n", ["p"], ["x", "y"]),
    ("P2", "struct P2 { int x; long y; int *p; };\n", ["p"], ["x", "y"]),
    ("P3", "struct P3 { int x; int *p; int y; };\n", ["p"], ["x", "y"]),
    ("P4", "struct In4 { int *q; int w; };\nstruct P4 { int x; struct In4 in; int y; };\n", ["in.q"], ["x", "y", "in.w"]),
    ("P5", "struct In5 { int w; int *q; };\nstruct P5 { struct In5 in; int x; int *p; };\n", ["p", "in.q"], ["x", "in.w"]),
    ("P6", "struct P6 { int *p; int *q; int x; };\n", ["p", "q"], ["x"]),
    ("Z2", "struct In2 { int a; int b; };\nstruct Z2 { int x; struct In2 in; long y; };\n", [], ["x", "in.a", "in.b", "y"]),
]
TYPEIDX = int(os.environ.get("ALIAS_TYPE", seed % len(TYPES)))
TN, HDR, PTRS, INTS = TYPES[TYPEIDX]
NONINT = {"Z1": ["y", "z"], "P1": ["y"], "P2": ["y"], "Z2": ["y"]}.get(TN, [])
AI = [f for f in INTS if f not in NONINT]      # the leaves of type int (their address is an int *)
ST = "struct " + TN
CFP = float(os.environ.get("ALIAS_CF", "0.25"))               # chance of a copy-free body
CLP = float(os.environ.get("ALIAS_CL", "0.08"))               # chance of a body that loads a pointer through (int **)ip with only one int required
CSP = float(os.environ.get("ALIAS_CS", "0.10"))                # chance of a body that stores a pointer through (int **)ip
FOCUS = float(os.environ.get("ALIAS_FOCUS", "0.18"))          # chance of a body built around one index or guard statement
PTRUSE = float(os.environ.get("ALIAS_PTRUSE", "0.35"))      # chance that a function of a pointer-member type touches its pointer members

# ------------------------------------------------------------------ statements
def K(): return C(["0", "1", "2", "3"])
def idx():
    if R() < 0.62: return C(["i", "j", "0", "1", "2", "3"])
    return C(["(d[0].x & 3)", "(s[j].x & 3)", "(e[i].x & 3)", "(t.x & 3)", "(d[i].x & 3)"])
LOC = 0.10 if PTRS else 0.3      # a record copied from a local is refused today when it has pointer members
def rd():
    if R() < LOC: return C(["t", "u"])
    return C(["d[%s]" % idx(), "s[%s]" % idx(), "e[%s]" % idx(), "d[%s]" % idx(), "(*d)", "(*s)", "(*e)"])
def rw():
    if R() < LOC: return C(["t", "u"])
    if PTRS and R() < 0.75: return C(["d[%s]" % idx(), "e[%s]" % idx(), "d[%s]" % idx(), "(*d)", "(*e)"])      # a source record that is written is refused more often
    return C(["d[%s]" % idx(), "e[%s]" % idx(), "s[%s]" % idx(), "d[%s]" % idx(), "(*d)", "(*e)", "(*s)"])
def leaf(r): return "%s.%s" % (r, C(INTS))
def aleaf(r): return "%s.%s" % (r, C(AI))
def iv(): return C([leaf(rd()), leaf(rd()), "*ip", "*jp", "o0", "o1", K()])
def il():
    r = R()
    if r < 0.55: return leaf(rw())
    if r < 0.70: return "*ip"
    if r < 0.80: return "*jp"
    return "*q0" if FL["q"] else leaf(rw())
def pm(): return "%s%s%s" % (C(["d->", "s->", "e->", "t."]), "", C(PTRS))          # a pointer member lvalue
def stmt(dd=0):
    r = R()
    c = [
        (0.16, lambda: "%s = %s;" % (rw(), rd())),
        (0.20, lambda: "{ %s w = %s; w.%s = %s; %s = w; }" % (ST, rd(), C(INTS), K(), rw())),
        (0.24, lambda: "{ %s *r = &%s; *r = %s; }" % (ST, rw(), rd())),
        (0.28, lambda: "{ %s *r = &%s; r->%s = %s; *r = %s; }" % (ST, rw(), C(INTS), K(), rd())),
        (0.32, lambda: "d[(%s.x) & 3] = %s;" % (rd(), rd())),
        (0.36, lambda: "%s = d[(%s.x) & 3];" % (rw(), rd())),
        (0.39, lambda: "{ %s *r = &d[%s]; *r = d[r->x & 3]; }" % (ST, idx())),
        (0.42, lambda: "{ %s *r = &s[%s]; d[r->x & 3] = *r; }" % (ST, idx())),
        (0.47, lambda: "%s = %s;" % (leaf(rw()), leaf(rd()))),
        (0.51, lambda: "%s = %s;" % (leaf(rw()), K())),
        (0.55, lambda: "%s = %s;" % (C(["*ip", "*jp"]), iv())),
        (0.59, lambda: "%s = %s;" % (il(), C(["*ip", "*jp"]))),
        (0.64, lambda: "{ int *r = &%s; %s = %s; *r = %s; }" % (aleaf(rw()), rw(), rd(), K())),
        (0.68, lambda: "{ int *r = &%s; *r = %s; %s = %s; }" % (aleaf(rw()), K(), rw(), rd())),
        (0.72, lambda: "{ int *r = &%s; int *r2 = &%s; %s = %s; *r = %s; *r2 = %s; }" % (aleaf(rw()), aleaf(rw()), rw(), rd(), K(), K())),
        (0.75, lambda: "if ((%s = %s) > 1) { %s } else { %s }" % (il(), iv(), stmt(dd + 1), stmt(dd + 1))),
        (0.78, lambda: "if (((%s = %s).x) > 1) { %s }" % (rw(), rd(), stmt(dd + 1))),
        (0.81, lambda: "%s = (%s = %s) + 1;" % (leaf(rw()), C(["*ip", "*jp"]), iv())),
        (0.84, lambda: "{ %s l[2]; l[0] = %s; l[1] = %s; l[%s] = l[%s]; %s = l[%s]; }" % (ST, rd(), rd(), K() if False else C(["0", "1"]), C(["0", "1"]), rw(), C(["0", "1"]))),
        (0.86, lambda: "*q0 = %s;" % K() if FL["q"] else "%s = %s;" % (rw(), rd())),
        (0.88, lambda: "*q1 = %s;" % iv() if FL["q"] else "%s = %s;" % (rw(), rd())),
    ]
    SRC = lambda: C(["s[2]", "(*s)", "e[1]", "(*e)", "s[3]"])     # reads none of i, j, o0, t
    EFF = [
        (1, lambda: "d[ck++ & 3] = %s;" % SRC()),
        (1, lambda: "d[ck++ & 3] = %s;" % SRC()),
        (1, lambda: "%s = s[ck++ & 3];" % C(["d[1]", "(*e)", "e[2]"])),
        (1, lambda: "e[(o0 = (o0 + 1) & 3)] = %s;" % SRC()),
        (1, lambda: "d[(*ip = %s) & 3] = %s;" % (K(), SRC())),
        (1, lambda: "d[(t.x = %s) & 3] = %s;" % (K(), C(["s[2]", "(*s)", "e[1]"]))),
        (1, lambda: "{ %s *r = d + (ck++ & 3); *r = %s; }" % (ST, SRC())),
        (1, lambda: "*(d + (ck++ & 3)) = %s;" % SRC()),
        (1, lambda: "d[ci++] = %s;" % SRC()),
        (1, lambda: "%s = s[cj++];" % C(["d[1]", "(*e)", "e[2]", "d[2]"])),
        (1, lambda: "{ %s *r = d + ci++; *r = %s; }" % (ST, SRC())),
        (2, lambda: (lambda a, b: "if (d[0].x == %s && s[1].x == %s) { d[d[0].x] = s[1]; }" % (a, b))(*C([("0", "1"), ("0", "2"), ("0", "3"), ("0", "1"), ("0", "2"), ("1", "0"), ("2", "1")]))),
        (2, lambda: (lambda a, b: "if (d[0].x == %s && s[1].x == %s) { d[d[0].x] = %s; }" % (a, b, C(["s[1]", "(*s)", "e[1]"])))(*C([("0", "1"), ("1", "0"), ("2", "0")]))),
        (2, lambda: (lambda a, b: "if (s[0].x == %s && d[1].x == %s) { d[s[0].x] = d[1]; }" % (a, b))(*C([("0", "1"), ("1", "0"), ("2", "1")]))),
        (2, lambda: "if (d[0].x == %s) { d[d[0].x] = %s; }" % (K(), C(["s[1]", "s[2]", "(*s)", "e[1]", "s[3]"]))),
        (2, lambda: "if (s[0].x == %s) { d[s[0].x] = %s; }" % (K(), C(["s[1]", "s[2]", "(*s)", "e[1]", "d[3]"]))),
        (2, lambda: "if (d[0].x == %s) { d[0] = d[d[0].x]; }" % K()),
        (2, lambda: "if (d[i].x == %s) { d[d[i].x] = %s; }" % (K(), C(["s[1]", "s[j]", "e[2]"]))),
        (1, lambda: "d[d[0].x & 3] = %s;" % C(["s[%s]" % C(["0", "1", "j", "2"]), "(*s)", "e[1]"])),
        (1, lambda: "d[s[0].x & 3] = %s;" % C(["s[%s]" % C(["1", "j", "2"]), "e[1]", "e[0]"])),
        (1, lambda: "{ %s *r = d; *r = d[r->x & 3]; }" % ST),
        (1, lambda: "d[d[i].x & 3] = d[%s];" % C(["j", "1", "2"])),
    ]
    tot = float(sum(w for w, f in EFF)); acc = 0.0; ce = []
    for w, f in EFF:
        acc += w; ce.append((0.60 + 0.30 * acc / tot, f))
    c = [(p * 0.60 / 0.88, f) for p, f in c] + ce
    c.sort(key=lambda z: z[0])
    if FL["ptr"]:
        c = [(p * 0.5, f) for p, f in c] + [
            (0.58, lambda: "%s[0] = %s;" % (pm(), K())),
            (0.62, lambda: "%s[0] = %s;" % (pm(), iv())),
            (0.66, lambda: "%s = %s;" % (pm(), pm())),
            (0.69, lambda: "if ((%s = %s) != 0) { %s }" % (pm(), pm(), stmt(dd + 1))),
            (0.72, lambda: "{ int *r = %s; %s = %s; r[0] = %s; }" % (pm(), rw(), rd(), K())),
            (0.75, lambda: "{ int *r = %s; %s = %s; %s[0] = %s; }" % (pm(), rw(), rd(), pm(), K())),
            (0.77, lambda: "%s = %s[0];" % (C(["*ip", "*jp"]), pm())),
            (0.79, lambda: "%s[0] = %s;" % (pm(), C(["*ip", "*jp"]))),
            (0.82, lambda: "%s = (int *)%s;" % (pm(), pm())),
            (0.84, lambda: "%s = (int *)(void *)%s;" % (pm(), pm())),
            (0.86, lambda: "*(int **)&%s = %s;" % (pm(), pm())),
            (0.88, lambda: "{ int *r = %s; %s = %s; *r = %s; }" % (pm(), pm(), pm(), K())),
        ]
        c.sort(key=lambda z: z[0])
    for p, f in c:
        if r < p: return f()
    if r < 0.93 and dd < 1:
        return "if (%s == %s) { %s } else { %s }" % (iv(), K(), stmt(dd + 1), stmt(dd + 1))
    if r < 0.97 and dd < 1:
        return "for (unsigned q = 0; q < 2; q++) {\n#pragma cereal invariant q <= 2\n %s %s }" % (stmt(dd + 1), stmt(dd + 1))
    return "%s = %s;" % (rw(), rd())

IDXP = float(os.environ.get("ALIAS_IDXP", "0.25"))   # chance that a function of a pointer-member type indexes its records (refused today)
def csstmt():
    srcs = ["jp", "ip", "ip + 1", "jp + 1"] + ([pm() for _ in range(3)] if PTRS else [])
    return C(["*(int **)ip = %s;", "*(int **)jp = %s;", "*(int **)ip = %s;"]) % C(srcs)
def copyfree(r):
    return not re.search(r"struct |(\(\*[dse]\)|\b[dse]\[[^\]]*\]|\b[tu])\s*=[^=]|\*r = |\*\(d \+|\bl\[", r)
def gstmt(done=()):
    if FL["cs"] and R() < 0.5: return csstmt()
    for _ in range(40):
        r = stmt()
        if FL["cf"] and not copyfree(r): continue
        if "ci++" in r and ("for (" in r or any("ci++" in q for q in done)): continue
        if "cj++" in r and ("for (" in r or any("cj++" in q for q in done)): continue
        if FL["idx"] or not re.search(r"\b[dse]\[", r): return r
    return "t = *s;"
# ---- a record call result stored (docs/PROVE_STRUCT_COPY_PLAN.md, C1, T3).  The callees' bodies exist only in the gcc driver (callees());
# the prover sees their prototypes with contracts (PROTOS), and each body satisfies its contract.  A store whose order C leaves open
# (6.5.2.2p10: the callee runs before or after the destination's operands are evaluated) is written as a marker; expand() turns it into
# the plain statement (mode 0), "call first" (1, a temporary then the store) or "address first" (2, a pointer to the destination then
# the call).  The driver runs all three; a claim any of them violates is false (truth is the union).
CALLN = int(os.environ.get("ALIAS_NC", str(NB // 2)))        # extra bodies built around a call result (after the NB of the rest, so those do not change)
PROTOS = ("%(st)s ca(int x);\n#pragma cereal ensures p->x == 0\n%(st)s cz(%(st)s *p, int x);\n#pragma cereal ensures return.x == 5\n"
          "%(st)s cr(int x);\n%(st)s cb(%(st)s *p, int x);\n#pragma cereal ensures p->x == 0 && q->x == 3\n%(st)s cq(%(st)s *p, %(st)s *q, int x);\n"
          "#pragma cereal ensures $len(return) >= 1\nint *gi(int *p, int x);\n#pragma cereal ensures $len(return) >= 1\n%(st)s *gr(%(st)s *p, int x);\n") % dict(st=ST)
INNER = {"P4": "struct In4", "P5": "struct In5"}.get(TN)      # the nested record of the type (it holds the pointer member in.q and the int in.w)
if INNER: PROTOS += "#pragma cereal ensures $len(return) >= 1\n%s *gn(%s *p, int x);\n" % (INNER, ST)
if PTRS: PROTOS += "#pragma cereal ensures $len(return) >= 1\nint **gpp(%s *p, int x);\n" % ST
PRETN = int(os.environ.get("ALIAS_NR", str(NB // 2)))        # extra bodies built around a returned pointer (after the call-result bodies, so those do not change)
def callees():
    fill = "".join("    r.%s = (x + gcn + %d) & 3;\n" % (f, k) for k, f in enumerate(INTS))
    fill += "".join("    r.%s = PBUF[(gcn + %d) %% 128];\n" % (p, k) for k, p in enumerate(PTRS))
    return ("static @ST ca(int x){ @ST r; memset(&r, 0, sizeof r); gcn++;\n" + fill + "    return r; }\n"
            "static @ST cz(@ST *p, int x){ @ST r = ca(x); p->x = 0; return r; }\n"
            "static @ST cr(int x){ @ST r = ca(x); r.x = 5; return r; }\n"
            "static @ST cb(@ST *p, int x){ @ST r = ca(x); p->x += 1; return r; }\n"
            "static @ST cq(@ST *p, @ST *q, int x){ @ST r = ca(x); p->x = 0; q->x = 3; return r; }\n"
            # the pointer-returning callees: where the result lies is drawn per call from a generator of their own (the driver's rnd() stream stays as it was)
            "static int GIB[4]; static @ST GRB;\n"
            "static unsigned grn(void){ gs ^= gs << 13; gs ^= gs >> 7; gs ^= gs << 17; return (unsigned)(gs >> 33); }\n"
            "static int *gi(int *p, int x){ switch (grn() % 6){ case 0: return p; case 1: return ip; case 2: return jp; case 3: return &d[x & 3].@I0; case 4: return &s[grn() & 3].@I1; default: return GIB; } }\n"
            "static @ST *gr(@ST *p, int x){ switch (grn() % 5){ case 0: return p; case 1: return &d[x & 3]; case 2: return &s[grn() & 3]; case 3: return &e[grn() & 3]; default: GRB = s[1]; return &GRB; } }\n"
            + ("static @IN GNB;\nstatic @IN *gn(@ST *p, int x){ switch (grn() % 4){ case 0: return &p->in; case 1: return &d[x & 3].in; case 2: return &s[grn() & 3].in; default: GNB = e[1].in; return &GNB; } }\n".replace("@IN", INNER) if INNER else "")
            + (vacallees() if VAN else "")
            + ("static int *GPB;\nstatic int **gpp(@ST *p, int x){ GPB = GIB; switch (grn() % 4){ case 0: return &p->@P0; case 1: return &d[x & 3].@P0; case 2: return &s[grn() & 3].@P1; default: return &GPB; } }\n" if PTRS else "")
            ).replace("@ST", ST).replace("@I0", AI[0]).replace("@I1", AI[-1]).replace("@P0", (PTRS or ["?"])[0]).replace("@P1", (PTRS or ["?"])[-1])
def mark(dst, call): return "\x01%s\x02%s\x03" % (dst, call)
def expand(body, mode):
    def one(m):
        dst, call = m.group(1), m.group(2)
        if mode == 1: return "{ %s tq = %s; %s = tq; }" % (ST, call, dst)
        if mode == 2: return "{ %s *pd = &(%s); *pd = %s; }" % (ST, dst, call)
        return "%s = %s;" % (dst, call)
    return re.sub("\x01(.*?)\x02(.*?)\x03", one, body)
def carg(): return C(["i", "j", "1", "2", "ci", "cj"])
def cptr():
    return C(["d", "e", "s", "d + 1", "&d[0]", "&e[1]", "&t", "&u", "&d[%s]" % C(["i", "j"])])      # the prover refuses a contract on a pointer it cannot place (&d[i])
def ccall():
    r = R()
    if r < 0.28: return "ca(%s)" % carg()
    if r < 0.34: return "cr(%s)" % carg()            # a contract on the result: refused today ("the rfield operation"), kept so that a change shows
    if r < 0.76: return "cz(%s, %s)" % (cptr(), carg())
    return "cb(%s, %s)" % (cptr(), carg())
def cstmt(done=()):
    r = R(); D = C(["(*d)", "d[%s]" % C(["0", "1", "2", "i", "j"]), "e[%s]" % C(["1", "i"]), "(*e)", "t", "u"])
    if r < 0.22: return mark(D, ccall())
    if r < 0.30: return mark(rw(), ccall())                                          # any destination: a memory read in it is refused or order-open
    if r < 0.42: return mark(D, "cz(&%s, %s)" % (D, carg()))                         # the callee is given the destination's own address
    if r < 0.46: return "e[0].x = 1; " + mark("d[e[0].x & 3]", "cq(e, d, %s)" % K())      # the callee sets e[0].x to 0 (what the index reads) and d[0].x to 3: the result lands in d[0] if the call runs first, in d[1] otherwise; a proof of d[0].x == 3 hoists the read
    if r < 0.50: return mark("d[(%s) & 3]" % C(["d[0].x", "e[i].x", "s[j].x", "e[0].x"]), "cz(%s, %s)" % (C(["d", "e", "&d[%s]" % C(["i", "0"])]), K()))
    if r < 0.66 and not any(" cw = " in q for q in done):                              # a local initialised from the call (at function scope: the claim may name it)
        init = C([ccall(), "cz(&cw, %s)" % carg(), "cz(&cw, %s)" % carg()])           # the last two: the declared local's own address
        return "%s cw = %s;%s" % (ST, init, C(["", " %s = cw;" % rw(), " %s = cw.%s;" % (leaf(rw()), C(INTS))]))
    if r < 0.70: return "%s = %s;" % (C(["t", "u"]), "cz(&t, %s)" % carg() if R() < 0.5 else ccall())
    if r < 0.76 and not any("ci++" in q or "int cv" in q for q in done): return "int cv = d[i & 3].x; " + mark("d[ci & 3]", "ca(ci++)")      # unsequenced: refused, and the orders differ (the element the result lands in)
    if r < 0.84 and not any("cc++" in q for q in done): return "{ unsigned cc = 0; %s }" % mark("d[cc]", "cz(d, cc++)")        # the result lands in d[1] if the call runs first, in d[0] otherwise: the contract says d[0].x == 0 after the call
    if r < 0.92 and not any("ck++" in q for q in done): return mark("d[ck++ & 3]", ccall().replace("ci", "1").replace("cj", "1"))
    if r < 0.96: return "for (unsigned q = 0; q < 2; q++) {\n#pragma cereal invariant q <= 2\n %s }" % mark(C(["d[q]", "e[q]"]), ccall())
    # a ?:, && or || in the destination or in the argument is a register after lowering (review of 2026-12-14: C1's destination and
    # argument tests looked through it; found by hand, not by this generator before these two shapes)
    if r < 0.975: return "e[0].x = 1; " + mark("d[(i & 1) ? (e[0].x & 3) : 1]", "cq(e, d, %s)" % K())     # the cq shape with the read behind a ?:
    if r < 0.99 and not any("ci++" in q or "int cv" in q for q in done):
        return "int cv = d[i & 3].x; " + mark("d[ci & 3]", "ca(%s)" % C(["(i & 1) ? ci++ : 0", "(i & 1) && (ci = 3)", "({ ci++; })"]))     # an unsequenced access behind the register
    return "%s = %s.%s;" % (leaf(rw()), ccall(), C(INTS))
# ---- a returned pointer used (the callees gi and gr above)
def gparg(): return C(["ip", "jp", "ip", ("&d[%s].%s" % (C(["0", "i", "j"]), C(AI))) if FL["idx"] else "&d->%s" % C(AI), "&s->%s" % C(AI), "&t.%s" % C(AI)])
def grarg(): return cptr() if FL["idx"] else C(["d", "e", "s", "d", "s", "&t", "&u"])
def pstmt(done=()):
    has = {v: any(" *%s = " % v in q for q in done) for v in ("cp", "cg", "cn")}
    decl = {"cp": lambda: "int *cp = gi(%s, %s);" % (gparg(), carg()), "cg": lambda: "%s *cg = gr(%s, %s);" % (ST, grarg(), carg()),
            "cn": lambda: "%s *cn = gn(%s, %s);" % (INNER, grarg(), carg())}
    left = [v for v in (("cp", "cg", "cn", "cn") if INNER else ("cp", "cg")) if not has[v]]
    if left and (not any(has.values()) or R() < 0.25): return decl[C(left)]()
    uses = []
    if has["cp"]: uses += ["*cp = %s;" % iv(), "*cp = %s;" % K(), "%s = *cp;" % il(), "cp[0] += 1;", "%s = *cp + 1;" % il()]
    if has["cg"]:
        uses += ["cg->%s = %s;" % (C(INTS), iv()), "%s = cg->%s;" % (il(), C(INTS)), "*cg = %s;" % rd(), "%s = *cg;" % rw(), "cg->%s = %s;" % (C(AI), K())]
        if PTRS: uses += ["cg->%s = %s;" % (C(PTRS), C(["ip", "jp", pm()])), "cg->%s[0] = %s;" % (C(PTRS), K()), "%s = cg->%s[0];" % (il(), C(PTRS)), "%s = cg->%s;" % (pm(), C(PTRS))]
    if has["cn"]:
        uses += ["cn->q = %s;" % C(["ip", "jp", pm()]), "cn->q[0] = %s;" % K(), "%s = cn->q[0];" % il(), "cn->w = %s;" % iv(), "%s = cn->q;" % pm(), "%s = cn->w;" % il(),
                 "%sin.q = %s;" % (C(["d->", "s->", "e->"]), C(["ip", "jp"]))]
    if PTRS and (has["cg"] or has["cn"]): uses.append("%s = %s;" % (pm(), C(["ip", "jp"])))      # a pointer member re-pointed through the caller's own record
    return C(uses)
# A result-pointer body that stores a pointer member and then reads one the stored cell may be is refused ("a pointer read after the
# function may have re-pointed it"), so a free mix of both tests little.  FL["pm"] = (members stored, members read) keeps the two apart:
# no member is stored, or one is stored and the others (if any) are read.  Such a body names neither local record (their
# member-by-member setup stores every pointer member) nor a whole-record copy through the result.
PMRE = re.compile(r"(?:->|\.)(%s)\b(\s*=(?!=))?" % "|".join(sorted(map(re.escape, PTRS), key=len, reverse=True))) if PTRS else None
def pmok(g):
    if not FL.get("pm"): return True
    if re.search(r"\b[tu]\b|(?:^|[;{}]\s*)\*cg = |= \*cg;", g): return False      # a whole-record copy through cg, not its declaration `T *cg = ...`
    return all(m.group(1) in FL["pm"][0 if m.group(2) else 1] for m in PMRE.finditer(g.replace("cn->q", "cn->in.q")))
def pmpick(f):
    for _ in range(80):
        g = f()
        if pmok(g): return g
    return "o1 = o1;"
# Cross-store bodies (env ALIAS_NX, default NB/4, after the result-pointer bodies, from a stream of their own): a caller's pointer member is
# read (xb, and its pointee xv), then a pointer is stored through a name the prover cannot place (a returned record cg, a returned nested
# record cn, a returned int **cq), and the claims compare the member read again with what was read before.  The store may land on the
# member read (the callee returned its record, or its member's address), so a proof of `X->M == xb` is false: the shape of the false
# proofs fixed by cell_key (a free record that may be another's member, 2026-12-15) and by its pointer level (a T ** element).
# Half the returned-record stores go to another pointer member where the type has one: rereading the member stored is refused by
# design (PARKED, stale cell), so only those decide a claim on the member read again (2026-12-16).
XSN = int(os.environ.get("ALIAS_NX", str(NB // 4))) if PTRS else 0
# Variadic-call bodies (env ALIAS_NV, default NB/5, last of all, from a stream of their own; d1, 2026-12-18): calls of an extern variadic
# `int cva(int n, ...)` and of an unprototyped extern `int cuv();` with pointer arguments into the caller's arrays (d->x, s[j].x, ip, jp ...).
# The prover sees only the declarations; it must treat each as an ordinary call (arguments sequenced, every memory object forgotten, a
# fresh int result).  The driver's definitions are real: cva reads its n pointers with va_arg, cuv takes two, and each writes through
# the arguments the seed's mode VM picks (0 all, 1 the last only, 2 the first only, 3 all, and d[0].x too, a memory passed to no one);
# both return the first pointer's value before any write.  A body presets the first argument's target, calls (the result in a local
# vr, in o0, or dropped), and claims compare the target and vr with the preset value and its successor, and with the other terms.
VAN = int(os.environ.get("ALIAS_NV", str(NB // 5)))
VM = random.Random(seed * 31 + 7).randrange(4)       # a generator of its own: the main stream is untouched
def vacallees():
    wr = "vm == 0 || vm == 3 || (vm == 1 && k == n - 1) || (vm == 2 && k == 0)"
    return ("#include <stdarg.h>\n"
            "static int cva(int n, ...){ int vm = %d; va_list ap; va_start(ap, n); int r = 0;\n"
            "    for (int k = 0; k < n; k++){ int *p = va_arg(ap, int *); if (k == 0) r = *p; if (%s) *p = (*p + 1) & 3; }\n"
            "    va_end(ap); if (vm == 3) d[0].x = (d[0].x + 1) & 3; return r; }\n"
            "static int cuv(int *a, int *b){ int vm = %d, r = *a; if (vm == 0 || vm == 3 || vm == 2) *a = (*a + 1) & 3; if (vm == 0 || vm == 3 || vm == 1) *b = (*b + 1) & 3;\n"
            "    if (vm == 3) d[0].x = (d[0].x + 1) & 3; return r; }\n") % (VM, wr, VM)
def varg():
    a = C(AI)
    o = [("ip", "*ip"), ("jp", "*jp"), ("&d->%s" % a, "d->%s" % a), ("&s->%s" % a, "s->%s" % a), ("&e->%s" % a, "e->%s" % a)]
    if FL["idx"]: o += [("&d[i].%s" % a, "d[i].%s" % a), ("&s[j].%s" % a, "s[j].%s" % a), ("&d[1].%s" % a, "d[1].%s" % a)]
    return C(o)
def vcall():
    if R() < 0.35:
        a = [varg(), varg()]; return "cuv(%s, %s)" % (a[0][0], a[1][0]), a
    a = [varg() for _ in range(C([1, 2, 2]))]
    return "cva(%d, %s)" % (len(a), ", ".join(x[0] for x in a)), a
def vstmt(done=()):
    have = any("int vr = " in q for q in done)
    if have and R() < 0.3: return "%s = vr;" % C(["o0", "o1", "*ip", "*jp"])
    call, args = vcall()
    k = int(K()); lv = args[0][1]
    pre = "%s = %d; " % (lv, k) if R() < 0.65 else ""
    if not have and R() < 0.6:
        if pre: FL["vi"].append((lv, k, True))       # the call returns the first target's value before any write: vr == k
        return pre + "int vr = %s;" % call
    if pre: FL["vi"].append((lv, k, False))
    return pre + (call + ";" if R() < 0.6 else "o0 = %s;" % call)
XS = [None]       # (record, member) the cross-store body read
def xsbody():
    X = C(["d", "s", "e"]); M = C(PTRS); M2 = C([p for p in PTRS if p != M] or [M]) if R() < 0.5 else M; v = C(["jp", "ip"]); a = (C(["d", "s", "e"]), carg())
    XS[0] = (X, M)
    st = ["int *xb = %s->%s; int xv = xb[0];" % (X, M)]
    ways = ["%s *cg = gr(%s, %s); cg->%s = %s;" % ((ST,) + a + (M2, v)), "int **cq = gpp(%s, %s); *cq = %s;" % (a + (v,))]
    if INNER and M == "in.q": ways += ["%s *cn = gn(%s, %s); cn->q = %s;" % ((INNER,) + a + (v,))] * 2
    st.append(C(ways))
    if R() < 0.3: st.append("%s = %s->%s[0];" % (C(["o0", "o1"]), X, M))
    return st
if VAN: PROTOS += "int cva(int n, ...);\nint cuv();\n"
BODY = [""]
def terms():
    ts = []
    recs = ["d[0]", "d[1]", "d[i]", "d[j]", "s[0]", "s[j]", "e[0]", "e[i]"] + ([v for v in "tu" if v in FL.get("loc", "tu")] if FL["lt"] else [])
    random.shuffle(recs)
    for r in recs[:5]:
        for f in INTS:
            if R() < 0.6: ts.append("%s.%s" % (r, f))
    ts += ["*ip", "*jp", "o0", "o1", "o2"][:3 + int(R() * 3)]
    if FL["q"]: ts += ["*q0", "*q1"]
    if FL["ptr"]:
        for p in PTRS: ts += ["d->%s[0]" % p, "s->%s[0]" % p] + (["t.%s[0]" % p] if FL["lt"] and "t" in FL.get("loc", "tu") else [])
        p = C(PTRS)
        ts += ["(d->%s == s->%s)" % (p, p), "(d->%s == e->%s)" % (p, p), "(s->%s == e->%s)" % (p, p), "(d->%s == ip)" % p]
    if R() < 0.3: ts.append("d[(s[0].x) & 3].x")
    for f in INTS:
        if R() < 0.5: ts += ["od_" + f.replace(".", "_"), "os_" + f.replace(".", "_"), "d[0]." + f, "d[1]." + f]
    if "d[0].x ==" in BODY[0] or "s[0].x ==" in BODY[0]:
        for f in INTS[1:]: ts += ["d[0]." + f, "od_" + f.replace(".", "_"), "os_" + f.replace(".", "_"), "s[1]." + f]
    if FL["cs"]:
        ts += ["*ip", "o2", "ip[1]", "*jp", "jp[1]", "o0"]
    if "ci++" in BODY[0] or "ci = 3)" in BODY[0] or "cj++" in BODY[0] or "ck++" in BODY[0] or "o0 =" in BODY[0] or "*ip =" in BODY[0] or "t.x =" in BODY[0]:
        ts += ["i", "j", "ci", "cj", "ck", "i + 1", "i + 2", "i + 3", "i + 4", "j + 1", "j + 2", "j + 3", "j + 4", "o0", "d[0].x", "d[1].x", "e[1].x", "e[2].x", "*ip"]
    if FL["call"]:       # what a contract on the result or on a pointer parameter says (cz zeroes p->x, cr returns x == 5), against the other members
        ts += ["0", "5", "d[0].x", "d[1].x", "e[0].x", "e[1].x", "s[0].x", "d[i].x", "e[j].x"] + (["t.x", "u.x"] if FL["lt"] else [])
        if " cw = " in BODY[0]: ts += ["cw.x", "cw.x", "cw.%s" % C(INTS)]
        if "cz(d, cc++)" in BODY[0]: ts += ["0", "d[0].x"]
        if "cq(e, d" in BODY[0]: ts += ["3", "d[0].x"]
        if "ca(ci++)" in BODY[0] or "ci = 3)" in BODY[0] or "? ci++ : 0" in BODY[0] or "{ ci++; }" in BODY[0]: ts += ["cv", "d[ci & 3].x", "d[(i + 1) & 3].x", "d[i & 3].x"]
    if FL["pret"]:
        ts += ["d[0].x", "d[1].x", "s[1].x", "e[0].x", "*ip", "*jp", "o0", "o1"]
        if "int *cp = " in BODY[0]: ts += ["*cp", "*cp"]
        if " *cg = " in BODY[0]:
            ts += ["cg->%s" % f for f in INTS]
            for p in PTRS: ts += ["cg->%s[0]" % p, "d->%s[0]" % p, "s->%s[0]" % p, "(cg->%s == d->%s)" % (p, p), "(cg->%s == ip)" % p]
        if " *cn = " in BODY[0]: ts += ["cn->w", "cn->q[0]", "d->in.q[0]", "s->in.q[0]", "d->in.w", "(cn->q == d->in.q)", "(cn->q == s->in.q)", "(cn->q == ip)"]
    if FL["xs"]:
        X, M = XS[0]
        ts += ["(%s->%s == xb)" % (X, M), "%s->%s[0]" % (X, M), "xv", "xb[0]", "(%s->%s == jp)" % (X, M), "*jp", "(%s->%s == ip)" % (X, M)]
    vk = set()
    if FL["va"]:
        ts += ["d[0].x", "d[1].x", "s[1].x", "e[0].x", "*ip", "*jp", "o0", "o1"]
        if "int vr = " in BODY[0]: ts.append("vr"); vk.add("vr")
        for lv, k, isvr in FL["vi"]: ts += [lv, str(k), str((k + 1) & 3)]; vk |= {lv, str(k), str((k + 1) & 3)}
    ts = [t for t in dict.fromkeys(ts) if pmok(t)]
    random.shuffle(ts)
    keep = [t for t in ts if (FL["xs"] and re.search(r"\bx[bv]\b|->", t)) or (FL["pret"] and re.match(r"\(?\*?c[gpn]\b", t)) or (FL["call"] and t in ("0", "3", "5", "d[0].x", "e[0].x", "cw.x", "cv", "d[i & 3].x", "d[ci & 3].x", "d[(i + 1) & 3].x")) or t in ("ci", "cj", "ck") or (t in ("*ip", "o2", "ip[1]", "*jp", "jp[1]") and FL["cs"]) or t[:4] in ("i + ", "j + ") or t.startswith("od_") or t.startswith("os_") or t == "d[0].y" or t == "s[1].y"]
    keep = [t for t in ts if t in vk] + keep
    return list(dict.fromkeys(keep + ts))[:20 if keep else 14]

# ------------------------------------------------------------------ the driver prelude (types, state, setup)
NP = len(PTRS)
def ipath(n, rec): return "%s.%s" % (rec, n)
PRE = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long long rs = 88172645463325252ULL;
static unsigned rnd(void){ rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 33); }
""" + HDR + r"""
#define NPS %(np)d
#define NREC 40
static %(st)s AD[8], AS[8], AE[8], WA[16];
static int IB[4] __attribute__((aligned(16))), JB[4] __attribute__((aligned(16)));
static int PBUF[128][4];
static int gcn;
static unsigned long long gs;   /* the pointer-returning callees' own generator: set from rs at each setup, so a function's runs repeat */
static int IPMIX, VIEWMIX;      /* per function: its body reads or writes a pointer through (int **)ip or jp; casts a pointer cell to (int **)& */
static %(st)s *REC(int n){ return n < 8 ? &AD[n] : n < 16 ? &AS[n-8] : n < 24 ? &AE[n-16] : &WA[n-24]; }
static int **PSLOT(int n){ %(st)s *r = REC((n / (NPS ? NPS : 1)) %% NREC); int k = NPS ? n %% NPS : 0; (void)r; (void)k;
%(pslot)s
    return 0; }
static int *ILOC(int n){ %(st)s *r = REC((n / %(ni)d) %% NREC); int k = n %% %(ni)d; (void)r;
%(iloc)s
    return IB; }
static void fillall(void){
    int pb = 0;
    gcn = 0; gs = rs ^ 0x9E3779B97F4A7C15ULL; if (!gs) gs = 1;
    for (int n = 0; n < NREC; n++){ %(st)s *r = REC(n);
%(fill)s
    }
    for (int k = 0; k < 4; k++){ IB[k] = rnd() %% 4; JB[k] = rnd() %% 4; }
    for (int a = 0; a < 128; a++) for (int k = 0; k < 4; k++) PBUF[a][k] = rnd() %% 4;
}
static %(st)s *d, *s, *e; static int *ip, *jp;
static void *heapv[4096]; static int nh;
static void *HM(size_t n){ void *p = malloc(n); heapv[nh++] = p; return p; }
static void hfree(void){ while (nh) free(heapv[--nh]); }
static void fillx(%(st)s *r){
%(fillx)s
}
static void setupx(int L){
    gcn = 0; gs = rs ^ 0x9E3779B97F4A7C15ULL; if (!gs) gs = 1;
    d = HM(4 * sizeof *d); s = HM(4 * sizeof *s); e = HM(4 * sizeof *e);
    for (int k = 0; k < 4; k++){ fillx(&d[k]); fillx(&s[k]); fillx(&e[k]); }
    ip = HM(L * sizeof(int)); jp = HM(L * sizeof(int));
    for (int k = 0; k < L; k++){ ip[k] = rnd() %% 4; jp[k] = rnd() %% 4; }
}
static void setup(int cls){
    fillall();
    d = AD; s = AS; e = AE; ip = IB; jp = JB;
    if (cls == 1){
        static const int off[] = {0, 0, 1, 2, 4, 5, 9, 12};
        d = WA + off[rnd() %% 8]; s = WA + off[rnd() %% 8]; e = WA + off[rnd() %% 8];
        switch (rnd() %% 5){
        case 0: ip = ILOC(24 * %(ni)d + rnd() %% (16 * %(ni)d)); jp = IB; break;
        case 1: ip = ILOC(24 * %(ni)d + rnd() %% (16 * %(ni)d)); jp = ILOC(24 * %(ni)d + rnd() %% (16 * %(ni)d)); break;
        case 2: ip = IB; jp = IB; break;
        case 3: ip = &WA[rnd() %% 8].%(i0)s; jp = ip; break;
        default: ip = &d[rnd() %% 4].%(i0)s; jp = &s[rnd() %% 4].%(i0)s; break;
        }
    }
    if ((cls == 2 || cls == 4) && NPS){
        int ne = 1 + rnd() %% 3;
        for (int q = 0; q < ne; q++){
            int kind = rnd() %% 8, a = rnd() %% 4, b = rnd() %% 4, pa = rnd() %% NPS, pb2 = rnd() %% NPS;
            int *rec_i = 0; (void)rec_i;
            if (cls == 4) switch (kind %% %(nmix)d){
%(mix)s
            }
            else {
            if (kind == 5 && IPMIX) kind = 1;                /* a pointer at ip read both as an int and as a pointer is class m */
            switch (kind){
            case 0: *PSLOT(a * NPS + pa) = *PSLOT((8 + b) * NPS + pb2); break;                    /* d[a].p = s[b].p */
            case 1: *PSLOT(a * NPS + pa) = *PSLOT(b * NPS + pb2); break;                          /* d[a].p = d[b].p */
            case 2: *PSLOT((8 + a) * NPS + pa) = *PSLOT((16 + b) * NPS + pb2); break;             /* s[a].p = e[b].p */
            case 3: *PSLOT(a * NPS + pa) = ILOC(rnd() %% (24 * %(ni)d)); break;                   /* d[a].p = some record's int member */
            case 4: *PSLOT((8 + a) * NPS + pa) = ILOC(rnd() %% (24 * %(ni)d)); break;
            case 5: *PSLOT(((rnd() %% 3) * 8 + a) * NPS + pa) = rnd() %% 2 ? ip : jp; break;       /* a pointer member at ip or jp */
            case 6: *PSLOT(a * NPS + pa) = &AD[b].%(i0)s; break;                                  /* at an int member of the same array */
            default: *PSLOT(((rnd() %% 3) * 8 + a) * NPS + pa) = &AD[a].%(i0)s; break;            /* at its own record's first int member */
            }
            }
        }
    }
}
"""
def prelude():
    ps = ""
    for k, p in enumerate(PTRS):
        ps += "    if (k == %d) return &r->%s;\n" % (k, p)
    ints = ""
    for k, f in enumerate(AI):
        ints += "    if (k == %d) return &r->%s;\n" % (k, f)
    fill = ""
    for f in INTS: fill += "        r->%s = rnd() %% 4;\n" % f
    for p in PTRS: fill += "        r->%s = PBUF[pb++ %% 128];\n" % p
    fx = "".join("    r->%s = rnd() %% 4;\n" % f for f in INTS) + "".join("    r->%s = HM(sizeof(int)); *r->%s = rnd() %% 4;\n" % (q, q) for q in PTRS)
    mc = ["*PSLOT(a * NPS + pa) = (int *)&AD[b]; break;                                   /* a pointer member at its own record, so at a pointer cell */",
          "*PSLOT(((rnd() % 3) * 8 + a) * NPS + pa) = (int *)PSLOT(b * NPS + pb2); break;       /* at a pointer cell of a record */",
          "*PSLOT(((rnd() % 3) * 8 + a) * NPS + pa) = IPMIX ? (rnd() % 2 ? ip : jp) : (int *)&AD[a]; break;     /* at ip or jp, read as an int and stored as a pointer */"]
    if NONINT: mc.append("*PSLOT(a * NPS + pa) = (int *)&AD[b].%s; break;                                /* at a member of another width */" % NONINT[0])
    mix = "".join("            case %d: %s\n" % (k, c) for k, c in enumerate(mc))
    return PRE % dict(nmix=len(mc), mix=mix, np=NP, st=ST, pslot=ps, iloc=ints, ni=len(AI), fill=fill, i0=INTS[0], fillx=fx.replace("%", "%%") if False else fx) + callees()

# ------------------------------------------------------------------ functions
SIG = "(%s *d, %s *s, %s *e, int *ip, int *jp, unsigned i, unsigned j)" % (ST, ST, ST)
ARGS = "(d, s, e, ip, jp, i, j)"
def ptrreq():
    return "".join(" && $len(%s->%s) >= 1" % (v, p) for v in "dse" for p in PTRS)
def baseq(cs): return "$len(d) >= 4 && $len(s) >= 4 && $len(e) >= 4 && $len(ip) >= %d && $len(jp) >= %d && i < 4 && j < 4" % ((2, 2) if cs else (1, 1))
def preamble():
    ix = FL["idx"]
    pre = "    unsigned ci = i, cj = j, ck = i;\n"
    s = ("    %s t = *s;\n    %s u = %s;\n" % (ST, ST, "d[1]" if ix else "*e")) if FL["lt"] else ""
    if FL["pret"]:       # only the local the body names, set member by member (two whole-record copies of a pointer-member type are refused today)
        s = "".join("    %s %s;%s\n" % (ST, v, "".join(" %s.%s = %s->%s;" % (v, f, src, f) for f in INTS + PTRS)) for v, src in (("t", "s"), ("u", "e")) if v in FL["loc"])
    s += "    int o0 = d->x, o1 = %s.x, o2 = ip[0];\n" % ("s[j]" if ix else "(*s)")
    s += pre
    for f in INTS: s += "    long od_%s = d->%s, os_%s = s->%s;\n" % (f.replace(".", "_"), f, f.replace(".", "_"), f)
    if FL["q"]: s += "    int *q0 = &%s.%s;\n    int *q1 = &%s.%s;\n" % ("d[i]" if ix else "(*d)", FL["l0"], "s[j]" if ix else "(*s)", FL["l1"])
    return s
bodies = []
for n in range(NB + CALLN + PRETN + XSN + VAN):
    if n == NB + CALLN: rstate = random.getstate(); random.seed(seed * 104729 + 71)      # the result-pointer bodies draw from their own stream
    if n == NB + CALLN + PRETN:
        if not PRETN: rstate = random.getstate()
        random.seed(seed * 104729 + 173)                                                    # and the cross-store bodies from another
    if n == NB + CALLN + PRETN + XSN: random.seed(seed * 104729 + 277)                      # and the variadic-call bodies from a last one
    FL = {"ptr": bool(PTRS) and R() < PTRUSE, "q": R() < 0.4, "idx": (not PTRS) or R() < IDXP, "l0": C(AI), "l1": C(AI), "cs": R() < CSP, "cl": bool(PTRS) and R() < CLP}
    if FL["cl"]: FL["cs"] = False; FL["ptr"] = False
    FL["call"] = NB <= n < NB + CALLN                              # a body built around a call result (the NB before it are as they were without calls)
    FL["pret"] = NB + CALLN <= n < NB + CALLN + PRETN              # a body built around a returned pointer
    FL["xs"] = NB + CALLN + PRETN <= n < NB + CALLN + PRETN + XSN  # a cross-store body
    FL["va"] = n >= NB + CALLN + PRETN + XSN                       # a body built around a variadic or unprototyped call
    FL["vi"] = []                                                  # (target, preset value, call result is the preset value) of a variadic body
    if FL["xs"]: FL.update(ptr=False, q=False, idx=False, cs=False, cl=False, cf=True)
    if FL["va"]: FL.update(ptr=False, cs=False, cl=False)
    if FL["call"]: FL["cl"] = FL["cs"] = False; FL["idx"] = True
    if FL["pret"]: FL["cl"] = FL["cs"] = False                     # indexed or not as the type's other bodies are: an indexed element of a pointer-member type is refused today
    FL["cf"] = FL["cs"] or FL["cl"] or (not FL["call"] and not FL["pret"] and R() < CFP) or (FL["pret"] and R() < 0.6)      # copy-free: no record assignment (trees without the split refuse every function with one)
    if FL["va"] and PTRS: FL["cf"] = True
    FL["pm"] = None
    if FL["pret"] and PTRS:
        r = R(); k = C(PTRS)
        if r < 0.40: FL["pm"] = ([], PTRS)
        elif r < 0.65: FL["pm"] = ([k], [p for p in PTRS if p != k])      # with one pointer member: stored, never read
        if FL["pm"]: FL["ptr"] = FL["idx"] = False; FL["cf"] = True
    sts = []
    if FL["xs"]: sts = xsbody()
    elif FL["call"]:
        for _ in range(random.randint(0, 2)): sts.append(gstmt(sts))
        for _ in range(random.randint(1, 2)): sts.append(cstmt(sts))
        if R() < 0.5: sts.append(gstmt(sts))
    elif FL["pret"]:
        for _ in range(random.randint(0, 1)): sts.append(pmpick(lambda: gstmt(sts)))
        sts.append(pmpick(lambda: pstmt(sts)))
        for _ in range(random.randint(2, 4)): sts.append(pmpick(lambda: pstmt(sts) if R() < 0.7 else gstmt(sts)))
    elif FL["va"]:
        for _ in range(random.randint(0, 1)): sts.append(gstmt(sts))
        sts.append(vstmt(sts))
        for _ in range(random.randint(0, 2)): sts.append(vstmt(sts) if R() < 0.6 else gstmt(sts))
        if R() < 0.5: sts.append(gstmt(sts))
    elif FL["cl"]:
        sts.append("%s = *(int **)%s;" % (C(["d->", "s->", "e->"]) + C(PTRS), C(["ip", "jp"])))
        for _ in range(random.randint(0, 2)): sts.append(gstmt(sts))
    elif R() < FOCUS:
        for _ in range(300):
            g = gstmt(sts)
            if re.search(r"\+\+|\]\.x == |d\[d\[|d\[s\[|\(o0 =|\(\*ip =|\(t\.x =", g): sts.append(g); break
        if R() < 0.4: sts.append(gstmt(sts))
    for _ in range(0 if sts else random.randint(2, 6)): sts.append(gstmt(sts))
    if FL["cl"]: body_cl = True
    body = "\n    ".join(sts)
    BODY[0] = body
    FL["lt"] = bool(re.search(r"\b[tu]\b", body))
    if FL["pret"]: FL["loc"] = [v for v in "tu" if re.search(r"\b%s\b" % v, body)]
    bodies.append((n, dict(FL), body, terms()))
    # (terms() uses FL, so it must run inside this iteration: done above)

if PRETN or XSN or VAN: random.setstate(rstate)
# stage 1: which pairs of terms are equal after the body, in class D (random fills; i, j, 0..3)
h = prelude()
for n, fl, body, ts in bodies:
    FL = fl
    h += "static void B%d%s { %s\n    long out[%d];\n    %s\n" % (n, "(%s *d, %s *s, %s *e, int *ip, int *jp, unsigned i, unsigned j, long *o)" % (ST, ST, ST), "", len(ts), "")
    h += preamble() + "    " + expand(body, 0) + "\n"
    for k, t in enumerate(ts): h += "    o[%d] = (long)(%s);\n" % (k, t)
    h += "}\n"
h += "int main(void){\n"
for n, fl, body, ts in bodies:
    K_ = len(ts)
    h += "{ int ok[%d][%d]; memset(ok, 0, sizeof ok); int tot = 0; rs = 88172645463325252ULL + %d;\n" % (K_, K_, n)
    h += "  for (int m = 0; m < 30; m++) for (unsigned ii = 0; ii < 4; ii++) for (unsigned jj = 0; jj < 4; jj++){ setup(0); long o[%d]; B%d(d, s, e, ip, jp, ii, jj, o); tot++;\n" % (K_, n)
    h += "    for (int a = 0; a < %d; a++) for (int b = a + 1; b < %d; b++) ok[a][b] += o[a] == o[b]; }\n" % (K_, K_)
    h += "  printf(\"B%d %%d\", tot); for (int a = 0; a < %d; a++) for (int b = a + 1; b < %d; b++) printf(\" %%d\", ok[a][b]); printf(\"\\n\"); }\n" % (n, K_, K_)
h += "return 0; }\n"
open(W + "/h1.c", "w").write(h)
r = subprocess.run(["gcc", "-w", "-O0", "-o", W + "/h1", W + "/h1.c"], capture_output=True, text=True)
if r.returncode:
    print(r.stderr[:3000]); sys.exit(2)
st1 = {}
for l in subprocess.run([W + "/h1"], capture_output=True, text=True, stdin=subprocess.DEVNULL).stdout.split("\n"):
    m = l.split()
    if m and m[0].startswith("B"): st1[int(m[0][1:])] = [int(x) for x in m[1:]]

# stage 2: emit the functions
funcs = []        # (name, text, pin or None, kind, cs)
dvar = []         # the same functions with the order of a call-result store changed (expand modes 1 and 2), run by the driver only
callf = set()     # names of the functions of the bodies built around a call result
pretf = set()     # and of those built around a returned pointer
xsf = set()       # and of the cross-store bodies
vaf = set()       # and of the variadic-call bodies
def pins(fl):
    p = C(PTRS)
    return C(["d->%s != s->%s" % (p, p), "d->%s != ip" % p, "s->%s != e->%s" % (p, p), "d->%s != e->%s" % (p, p), "d->%s != jp" % p])
for n, fl, body, ts in bodies:
    FL = fl
    K_ = len(ts); tot = st1[n][0]; cnt = st1[n][1:]
    pairs = []; k = 0
    for a in range(K_):
        for b in range(a + 1, K_):
            pairs.append((a, b, cnt[k])); k += 1
    isconst = lambda t: t.isdigit()
    good = [(a, b) for a, b, c in pairs if c == tot and not (isconst(ts[a]) and isconst(ts[b]))]
    mixed = [(a, b) for a, b, c in pairs if 0 < c < tot]
    bad = [(a, b) for a, b, c in pairs if c == 0]
    random.shuffle(good); random.shuffle(mixed); random.shuffle(bad)
    if fl["pret"]:       # claims that read through the result first
        thru = lambda pr: not any(re.match(r"\(?\*?c[gpn]\b", ts[k]) for k in pr)
        good.sort(key=thru); mixed.sort(key=thru)
    if fl["xs"]:         # claims on the member read again first
        again = lambda pr: not any("->" in ts[k] for k in pr)
        good.sort(key=again); mixed.sort(key=again); bad.sort(key=again)
    picks = [("T", p) for p in good[:2]] + [("F", p) for p in (mixed[:2] or bad[:1])]
    for X, B in (("ci", "i"), ("cj", "j"), ("ck", "i")):
        gs = set(good) | {(y, x) for x, y in good}
        if X in ts and B + " + 1" in ts and (ts.index(X), ts.index(B + " + 1")) in gs: picks.append(("T", (ts.index(X), ts.index(B + " + 1"))))
        for m in range(2, min(4, len(INTS)) + 1):
            if X in ts and B + " + %d" % m in ts: picks.append(("F", (ts.index(X), ts.index(B + " + %d" % m))))
    for f in INTS[1:]:
        n_ = f.replace(".", "_")
        for A_, B_ in (("d[0]." + f, "od_" + n_), ("d[0]." + f, "os_" + n_), ("d[0]." + f, "s[1]." + f)):
            if A_ in ts and B_ in ts and "d[0].x ==" in body:
                pr = (ts.index(A_), ts.index(B_))
                picks.append(("F" if (pr in gs or pr[::-1] in gs) is False else "T", pr))
    if fl["call"]:       # what a contract says of the destination or the declared local (cz zeroes p->x), and the index an incrementing argument leaves
        for A_, B_ in [(a, "0") for a in ("d[0].x", "d[1].x", "e[0].x", "cw.x", "t.x")] + [("d[0].x", "3")] + [("d[ci & 3].x", "d[(i + 1) & 3].x"), ("cv", "d[i & 3].x")]:
            if A_ in ts and B_ in ts: picks.append(("C", (ts.index(A_), ts.index(B_))))
    if fl["va"]:         # the target of a call keeps its preset value (false when the callee writes it), and the result is the preset value or not
        for lv, k, isvr in fl["vi"]:
            for A_, B_ in [(lv, str(k))] + ([("vr", str(k)), ("vr", str((k + 1) & 3))] if isvr else []):
                if A_ in ts and B_ in ts: picks.append(("C", (ts.index(A_), ts.index(B_))))
    if "(int **)i" in body and fl["cs"]:
        for A_, B_ in (("*ip", "o2"), ("ip[1]", "o2"), ("*jp", "o2")):
            if A_ in ts and B_ in ts: picks.append(("F", (ts.index(A_), ts.index(B_))))
    if fl["ptr"] and pairs:
        allp = good + mixed
        if allp: picks.append(("P", C(allp)))
    for c, (kind, (a, b)) in enumerate(picks):
        pin = pins(fl) if kind == "P" else None
        rq = baseq(fl["cs"]) + (ptrreq() if PTRS else "") + ((" && " + pin) if pin else "")
        mkf = lambda nm, mode: ("int %s%s\n{\n#pragma cereal requires %s\n#pragma cereal ensures return == 1\n%s    %s\n    return (%s == %s) && 1;\n}\n"
                                % (nm, SIG, rq, preamble(), expand(body, mode), ts[a], ts[b]))
        nm = "V%d_%d" % (n, c)
        funcs.append((nm, mkf(nm, 0), pin, kind, fl["cs"]))
        if "\x01" in body:       # the orders C leaves open: the driver runs the call first, and the destination's address first, under the same name's truth
            dvar += [(nm + "_m%d" % m, mkf(nm + "_m%d" % m, m), pin, kind, fl["cs"]) for m in (1, 2)]
        if fl["call"]: callf.add(nm)
        if fl["pret"]: pretf.add(nm)
        if fl["xs"]: xsf.add(nm)
        if fl["va"]: vaf.add(nm)
src = HDR + PROTOS + "".join(f[1] for f in funcs)
cf = W + "/f.c"; open(cf, "w").write(src)
d = prelude() + "".join(f[1] for f in funcs + dvar)
d += "int main(int argc, char **argv){\n    const char *skip = getenv(\"SKIP\");\n"
for name, text, pin, kind, nop in funcs + dvar:
    d += "    if (!skip || !strstr(skip, \" %s \")) { int mask;\n" % name
    d += "      IPMIX = %d; VIEWMIX = %d;\n" % (int("(int **)i" in text or "(int **)j" in text), int("(int **)&" in text))
    d += "      for (int cls = 0; cls < 5; cls++){ if (cls == 1 && %d) continue; if (cls == 4 && !NPS) continue; mask = 0; printf(\"RUN %s %%d\\n\", cls); fflush(stdout); rs = 88172645463325252ULL + %d + cls; int fills = cls == 0 ? 40 : 24;\n" % (int(nop), name, int(name[1:].split("_")[0]) * 31 + int(name.split("_")[1]))
    d += "        for (int m = 0; m < fills && !mask; m++) for (unsigned i = 0; i < 4; i++) for (unsigned j = 0; j < 4; j++){ if (cls == 3) setupx(%d); else setup(cls);\n" % (2 if nop else 1)
    if pin: d += "          if (!(%s)) { if (cls == 3) hfree(); continue; }\n" % pin
    d += "          int rr = %s%s; if (cls == 3) hfree(); if (rr != 1) { mask = 1; break; } }\n" % (name, ARGS)
    d += "        printf(\"RES %s %%d %%d\\n\", cls == 2 && VIEWMIX ? 4 : cls, mask); fflush(stdout); } }\n" % name
d += "    return 0; }\n"
open(W + "/d.c", "w").write(d)
r = subprocess.run(["gcc", "-w", "-O0", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-o", W + "/d", W + "/d.c"], capture_output=True, text=True)
if r.returncode:
    print(r.stderr[:3000]); sys.exit(2)
truth = {}; san = []
skip = " "
bs = lambda nm: re.sub(r"_m\d$", "", nm)       # a reordered variant's truth belongs to the function it varies
for attempt in range(len(funcs) + len(dvar) + 1):      # one more run per function the sanitizer stops in
    p = subprocess.run([W + "/d"], capture_output=True, text=True, stdin=subprocess.DEVNULL, env=dict(os.environ, SKIP=skip, ASAN_OPTIONS="detect_leaks=0"))
    last = None
    for l in p.stdout.split("\n"):
        m = re.match(r"^RUN (\w+) (\d)$", l)
        if m: last = (m.group(1), int(m.group(2))); continue
        m = re.match(r"^RES (\w+) (\d) (\d)$", l)
        if m:
            truth[bs(m.group(1))] = truth.get(bs(m.group(1)), 0) | (int(m.group(3)) << int(m.group(2)))
            last = None
    if p.returncode == 0: break
    if last is None: print("driver died without a function", p.stderr[:500]); break
    if last[1] == 3: truth[bs(last[0])] = truth.get(bs(last[0]), 0) | 8       # an abort with exactly-sized arrays: a legal call is undefined behaviour
    elif last[1] == 4: truth[bs(last[0])] = truth.get(bs(last[0]), 0) | 16   # an abort with pointer members aliased through another view: a violation of class m
    else: san.append(bs(last[0]))
    skip += last[0] + " "
    if attempt == 0 or last[1] == 3 and not os.path.exists(W + "/san3.txt"): open(W + ("/san3.txt" if last[1] == 3 else "/san0.txt"), "w").write(p.stderr[:1500])
notruth = [f[0] for f in funcs if f[0] not in truth and f[0] not in san]
if notruth:
    print("seed %d: the driver gave no truth for %d functions (%s ...): no verdict" % (seed, len(notruth), " ".join(notruth[:6]))); sys.exit(2)
# tree runs
env = dict(os.environ, PATH=HOME + "/tools/z3/usr/bin:" + os.environ["PATH"], CEREAL_PROVE_MEMO="")     # no failure memo: every goal is decided
def parse(out):
    res = {}; banner = {}
    for l in out.split("\n"):
        m = re.match(r"^(\w+): unsupported: (.*)$", l)
        if m: res[m.group(1)] = "R"; continue
        m = re.match(r"^(\w+): assuming (.*); proved provided", l)
        if m: banner[m.group(1)] = m.group(2); continue
        m = re.match(r"^(\w+): (\d+) proved, (\d+) not proved, (\d+) unsupported", l)
        if m: res[m.group(1)] = "R" if int(m.group(4)) else ("N" if int(m.group(3)) else "P" if int(m.group(2)) else "N")
    return res, banner
NAMES = [f[0] for f in funcs]
KIND = {f[0]: f[3] for f in funcs}
open(W + "/kinds.txt", "w").write("".join("%s %s %d\n" % (k, KIND[k], truth.get(k, -1)) for k in KIND))
tviol = sum(1 for k, v in truth.items() if KIND[k] == "T" and v & 1)
print("seed %d type %s bodies %d funcs %d sanitizer-aborts %d (%s) truth: D-viol %d (of which claims derived true in D: %d) P-viol %d M-viol %d m-viol %d X-viol %d" % (
    seed, TN, NB, len(funcs), len(san), " ".join(san[:6]), sum(1 for v in truth.values() if v & 1), tviol, sum(1 for v in truth.values() if v & 2), sum(1 for v in truth.values() if v & 4), sum(1 for v in truth.values() if v & 16), sum(1 for v in truth.values() if v & 8)), flush=True)
nfalse = 0
for t in [BIN]:
    out = subprocess.run([t, "check", "--target=x86_64-linux-gnu", "--prove", cf], capture_output=True, text=True, stdin=subprocess.DEVNULL, env=env).stdout
    open(W + "/out_bin.txt", "w").write(out)
    res, banner = parse(out)
    cnt = {"R": 0, "N": 0, "P": 0}; fp = []; exc = {"P": 0, "m": 0}; trueP = 0; ptrbanner = 0; ncall = 0; npret = 0; dpret = 0; nxs = 0; dxs = 0; nva = 0; dva = 0
    for nme in NAMES:
        v = res.get(nme, "R"); cnt[v] += 1
        ncall += v == "P" and nme in callf
        npret += v == "P" and nme in pretf
        dpret += v != "R" and nme in pretf
        nxs += v == "P" and nme in xsf
        dxs += v != "R" and nme in xsf
        nva += v == "P" and nme in vaf
        dva += v != "R" and nme in vaf
        if v != "P" or nme in san: continue
        tv = truth.get(nme, 0)
        has6 = "objects and arrays held by pointer fields" in banner.get(nme, "")
        ptrbanner += has6
        bad = tv & 13 or (tv & 16 and not has6)
        if bad: fp.append("%s[%s%s%s%s%s]" % (nme, "D" if tv & 1 else "", "P" if tv & 2 else "", "M" if tv & 4 else "", "m" if tv & 16 else "", "X" if tv & 8 else ""))
        else:
            trueP += 1
            if tv & 2: exc["P"] += 1
            if tv & 16: exc["m"] += 1
    nfalse += len(fp)
    print("seed %d bin funcs %d refused %d notproved %d proved %d (true %d, pointer-banner %d, excused P %d Mmixed %d, call-result bodies: %d funcs, %d proved, result-pointer bodies: %d funcs, %d decided, %d proved, cross-store bodies: %d funcs, %d decided, %d proved, variadic-call bodies (mode %d): %d funcs, %d calls, %d decided, %d proved) FALSE PROOFS: %s" % (
        seed, len(NAMES), cnt["R"], cnt["N"], cnt["P"], trueP, ptrbanner, exc["P"], exc["m"], len(callf), ncall, len(pretf), dpret, npret, len(xsf), dxs, nxs,
        VM, len(vaf), sum(len(re.findall(r"\bc(?:va|uv)\(", f[1])) for f in funcs if f[0] in vaf), dva, nva, fp), flush=True)
sys.exit(1 if nfalse else 0)
