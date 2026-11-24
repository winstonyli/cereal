/* prove_vc.c - the obligation generator of --prove (docs/PROVE_OBLIGATIONS_DESIGN.md): one function's Cfg
 * and its #pragma cereal specs become solver goals (prove_smt.h) and a per-obligation report.
 *
 * Execution is symbolic and forward over the placed blocks.  A cut point is the target of a retreating edge
 * (design decision e3); the code after it is a region analysed from a havoced state, under the requires and the
 * invariants of that cut point.  Reaching a cut point ends a path and yields that point's invariant goals. */
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "c/cexpr_int.h"
#include "c/prove_smt.h"
#include "c/tcfg_int.h"

#define RLIMIT 100000000UL

enum { V_BV, V_BOOL, V_PTR, V_INT };

typedef struct Val {
    uint8_t k, w;
    bool sgn;
    int al;                 /* V_PTR: the allocation */
    PsT t;                  /* V_PTR: the offset in elements, 64 bits; V_INT: an Int term (a spec value that left 64 bits) */
} Val;

/* a local or parameter (sym), or a virtual register of the lowering (reg: sym is the register number) */
typedef struct Slot { uint32_t sym; uint8_t w; bool sgn, param, reg; } Slot;
typedef struct Alloc { uint32_t sym; uint8_t w; bool sgn, stored; PsT len, mem0; } Alloc;

typedef struct St {
    PsT *loc, *mem;         /* per slot, per allocation */
    VEC(PsT) hy;            /* the path condition and the accesses assumed in bounds */
    struct St *next;        /* the states waiting at one block (Ctx.pend) */
} St;

typedef struct Goal { SrcLoc loc; const char *label; uint32_t region; PsT conj; } Goal;
typedef struct Region { uint32_t blk; PsT *base; size_t nbase; } Region;
typedef struct SpecAt { uint32_t cut, node; } SpecAt;

typedef struct Ctx {
    Cfg *L;
    Checker *c;
    Ps ps;
    const uint32_t *ord;
    jmp_buf jb;
    char why[400];
    char refs[400];         /* scan_syms: the distinct symbol refusals so far, "; "-joined */
    VEC(Slot) sl;
    VEC(Alloc) al;
    uint32_t nblk;
    uint8_t *cut;           /* per block id */
    uint8_t *body;          /* nblk x nblk: body[c * nblk + b], b in c's natural loop */
    uint8_t *queued;
    VEC(SpecAt) inv;
    VEC(uint32_t) ens, req;
    VEC(PsT) reqt;
    VEC(Goal) goals;
    VEC(Region) regs;
    VEC(void *) blobs;
    VEC(struct St *) sts;
    VEC(uint32_t) es, et;
    VEC(PsT) base;
    St **pend;              /* per block: the states that arrived and wait for the block to run */
    unsigned cur, nfresh;
    bool inspec;
    Val ret;
    unsigned proved, bad;       /* the report's counts (in Ctx: prove_func's locals would be clobbered by longjmp) */
} Ctx;

static const char *const opn[TO_COUNT] = {
#define X(n, s) s,
    TAST_OPS(X)
#undef X
};

static Val unsup(Ctx *x, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(x->why, sizeof x->why, fmt, ap);
    va_end(ap);
    longjmp(x->jb, 1);
}

/* A refusal that scan_syms may collect instead of ending the run: every distinct reason is listed in the report, so what
 * hides behind the first one is visible (survey q2). */
static void note(Ctx *x, const char *fmt, ...)
{
    char r[160];
    size_t n = strlen(x->refs);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(r, sizeof r, fmt, ap);
    va_end(ap);
    if (strstr(x->refs, r))
        return;
    if (n + strlen(r) + 6 > sizeof x->refs) {
        if (n + 4 <= sizeof x->refs && !strstr(x->refs, "..."))
            snprintf(x->refs + n, sizeof x->refs - n, "...");
        return;
    }
    snprintf(x->refs + n, sizeof x->refs - n, "%s%s", n ? "; " : "", r);
}

static void *xa(Ctx *x, size_t n)
{
    void *p = xcalloc(1, n ? n : 1);
    vec_push(&x->blobs, p);
    return p;
}

static const char *fmt_a(Ctx *x, const char *fmt, const char *a)
{
    size_t n = strlen(fmt) + strlen(a) + 1;
    char *s = xa(x, n);
    snprintf(s, n, fmt, a);
    return s;
}

static PsT op2(Ctx *x, int op, PsT a, PsT b) { return ps_op(&x->ps, op, a, b); }
static PsT notq(Ctx *x, PsT a) { return ps_op(&x->ps, PS_NOT, a, 0); }
static PsT andq(Ctx *x, PsT a, PsT b) { return a ? op2(x, PS_AND, a, b) : b; }

static PsT and_all(Ctx *x, const PsT *t, size_t n)
{
    PsT r = 0;
    size_t i;
    for (i = 0; i < n; i++)
        r = andq(x, r, t[i]);
    return r;
}

static Val mkv(int k, PsT t, unsigned w, bool sgn)
{
    Val v;
    memset(&v, 0, sizeof v);
    v.k = (uint8_t)k;
    v.t = t;
    v.w = (uint8_t)w;
    v.sgn = sgn;
    return v;
}

/* ---- types ---- */

static bool int_ty(Ctx *x, TypeId t, unsigned *w, bool *sgn)
{
    Checker *c = x->c;
    unsigned b;
    if (!type_is_integer(&c->tt, t))
        return false;
    b = int_bits(c, t);
    if (b < 8)
        b = 8;                              /* _Bool */
    if (b != 8 && b != 16 && b != 32 && b != 64)
        return false;
    *w = b;
    *sgn = type_is_signed(&c->tt, t);
    return true;
}

static int slot_of(Ctx *x, uint32_t sym, bool reg)
{
    size_t i;
    for (i = 0; i < x->sl.len; i++)
        if (x->sl.data[i].sym == sym && x->sl.data[i].reg == reg)
            return (int)i;
    return -1;
}

static int alloc_of_sym(Ctx *x, uint32_t sym)
{
    size_t i;
    for (i = 0; i < x->al.len; i++)
        if (x->al.data[i].sym == sym)
            return (int)i;
    return -1;
}

static const char *sym_name(Ctx *x, uint32_t sym) { return cident(x->c, csym(x->c, sym)->name); }

/* The allocation a pointer expression walks from, read off its tree. */
static int ptr_alloc(Ctx *x, uint32_t n)
{
    const TNode *t = nd(x->L, n);
    int a;
    switch (t->op) {
    case TO_PTRADD: case TO_CAST: case TO_DEREF: return ptr_alloc(x, kid(x->L, n, 0));
    case TO_LOAD:
        t = nd(x->L, kid(x->L, n, 0));
        if (t->op == TO_SYM && (a = alloc_of_sym(x, t->sym)) >= 0)
            return a;
        break;
    default: break;
    }
    unsup(x, "a pointer that is not a parameter plus an index");
    return -1;
}

/* Finds the parameters and locals, and which allocations are stored to.  A symbol outside the subset is noted and skipped, so
 * the refusal lists every one; the run ends after the scan. */
static void scan_syms(Ctx *x)
{
    El *e = x->L->e;
    Checker *c = x->c;
    size_t i, j;
    U32Vec decl = {0};
    x->refs[0] = 0;
    for (i = 0; i < e->nodes.len; i++)
        if (e->nodes.data[i].op == TO_LOCAL)
            vec_push(&decl, e->nodes.data[i].sym);
    for (i = 0; i < e->nodes.len; i++) {
        const TNode *t = &e->nodes.data[i];
        const CSym *s;
        bool isdecl = false;
        unsigned w;
        bool sg;
        if (t->op == TO_REG && slot_of(x, (uint32_t)t->val, true) < 0) {      /* a register the lowering made: an integer slot */
            Slot sl;
            if (!int_ty(x, t->ty, &w, &sg)) {
                note(x, "a register of a type outside the subset");
                continue;
            }
            sl.sym = (uint32_t)t->val; sl.w = (uint8_t)w; sl.sgn = sg; sl.param = false; sl.reg = true;
            vec_push(&x->sl, sl);
            continue;
        }
        if (t->op != TO_SYM || slot_of(x, t->sym, false) >= 0 || alloc_of_sym(x, t->sym) >= 0)
            continue;
        s = csym(c, t->sym);
        if (!(t->sym & SYM_LOCAL) || s->kind != CS_OBJ || s->sc == SC_STATIC || s->sc == SC_EXTERN) {
            note(x, "the global, static or function %s", cident(c, s->name));
            continue;
        }
        for (j = 0; j < decl.len; j++)
            isdecl |= decl.data[j] == t->sym;
        if (is_ptr(c, t->ty)) {
            Alloc a;
            memset(&a, 0, sizeof a);
            if (isdecl) {
                note(x, "the pointer local %s", cident(c, s->name));
                continue;
            }
            if (!int_ty(x, pointee(c, t->ty), &w, &sg)) {
                note(x, "the pointer %s to a non-integer", cident(c, s->name));
                continue;
            }
            a.sym = t->sym; a.w = (uint8_t)w; a.sgn = sg;
            vec_push(&x->al, a);
        } else if (int_ty(x, t->ty, &w, &sg)) {
            Slot sl;
            sl.sym = t->sym; sl.w = (uint8_t)w; sl.sgn = sg; sl.param = !isdecl; sl.reg = false;
            vec_push(&x->sl, sl);
        } else {
            note(x, "the object %s of a type outside the subset", cident(c, s->name));
        }
    }
    vec_free(&decl);
    if (x->refs[0]) {
        snprintf(x->why, sizeof x->why, "%s", x->refs);
        longjmp(x->jb, 1);
    }
    for (i = 0; i < e->nodes.len; i++) {
        const TNode *t = &e->nodes.data[i];
        if (t->op == TO_STORE && e->nodes.data[e->kids.data[t->kid0]].op == TO_DEREF)
            x->al.data[ptr_alloc(x, e->kids.data[t->kid0])].stored = true;
    }
}

/* ---- the state ---- */

static void push_hy(St *s, PsT t) { vec_push(&s->hy, t); }

static St *st_init(Ctx *x, unsigned rg)
{
    size_t i;
    char nm[48];
    St *s = xa(x, sizeof *s);
    vec_push(&x->sts, s);
    s->loc = xa(x, x->sl.len * sizeof(PsT));
    s->mem = xa(x, x->al.len * sizeof(PsT));
    for (i = 0; i < x->sl.len; i++) {
        const Slot *sl = &x->sl.data[i];
        if (sl->param)
            snprintf(nm, sizeof nm, "p%zu_%.14s", i, sym_name(x, sl->sym));
        else if (sl->reg)
            snprintf(nm, sizeof nm, "t%zu_r%u", i, rg);
        else
            snprintf(nm, sizeof nm, "v%zu_%.14s_r%u", i, sym_name(x, sl->sym), rg);
        s->loc[i] = ps_var(&x->ps, nm, PS_BV, sl->w);
    }
    for (i = 0; i < x->al.len; i++) {
        const Alloc *a = &x->al.data[i];
        if (rg == 0 || !a->stored)
            s->mem[i] = a->mem0;
        else {
            snprintf(nm, sizeof nm, "M%zu_r%u", i, rg);
            s->mem[i] = ps_var(&x->ps, nm, PS_ARR, a->w);
        }
    }
    return s;
}

static St *st_copy(Ctx *x, const St *s)
{
    St *r = xa(x, sizeof *r);
    vec_push(&x->sts, r);
    r->loc = xa(x, x->sl.len * sizeof(PsT));
    r->mem = xa(x, x->al.len * sizeof(PsT));
    memcpy(r->loc, s->loc, x->sl.len * sizeof(PsT));
    memcpy(r->mem, s->mem, x->al.len * sizeof(PsT));
    r->hy.data = NULL;
    r->hy.len = 0;
    r->hy.cap = 0;
    r->next = NULL;
    {
        size_t i;
        for (i = 0; i < s->hy.len; i++)
            vec_push(&r->hy, s->hy.data[i]);
    }
    return r;
}

/* ---- goals ---- */

static void add_goal(Ctx *x, St *s, SrcLoc loc, const char *label, PsT g)
{
    PsT pc = and_all(x, s->hy.data, s->hy.len), term = pc ? op2(x, PS_IMP, pc, g) : g;
    size_t i;
    Goal n;
    for (i = 0; i < x->goals.len; i++) {
        Goal *o = &x->goals.data[i];
        if (o->region == x->cur && o->loc == loc && !strcmp(o->label, label)) {
            o->conj = op2(x, PS_AND, o->conj, term);
            return;
        }
    }
    n.loc = loc; n.label = label; n.region = x->cur; n.conj = term;
    vec_push(&x->goals, n);
}

/* ---- expressions ---- */

static Val ev(Ctx *x, St *s, uint32_t n);

static PsT cnd(Ctx *x, Val v)
{
    if (v.k == V_BOOL)
        return v.t;
    if (v.k == V_PTR)
        unsup(x, "a pointer used as a condition");
    if (v.k == V_INT)
        return notq(x, op2(x, PS_EQ, v.t, ps_intc(&x->ps, 0)));
    return notq(x, op2(x, PS_EQ, v.t, ps_bvc(&x->ps, v.w, 0)));
}

static Val bv(Ctx *x, Val v)
{
    if (v.k == V_INT)
        return unsup(x, "an exact spec value beyond 64 bits where a bit-vector is expected");
    if (v.k == V_BOOL && v.w && !x->inspec)     /* a comparison used as a value: 1 or 0 at its C type */
        return mkv(V_BV, ps_ite(&x->ps, v.t, ps_bvc(&x->ps, v.w, 1), ps_bvc(&x->ps, v.w, 0)), v.w, v.sgn);
    if (v.k != V_BV)
        return unsup(x, "a comparison or pointer used as a value");
    return v;
}

/* A condition result, typed as the node it came from (int for a comparison, _Bool for a cast), so bv() can read it as a number. */
static Val boolv(Ctx *x, TypeId ty, PsT c)
{
    unsigned w;
    bool sg;
    if (!int_ty(x, ty, &w, &sg))
        return mkv(V_BOOL, c, 0, false);
    return mkv(V_BOOL, c, w, sg);
}

/* A spec number (a bit-vector Val or an exact Int one) as an Int term: the value its bits mean. */
static PsT ival(Ctx *x, Val v)
{
    if (v.k == V_INT)
        return v.t;
    return ps_b2i(&x->ps, bv(x, v).t, v.sgn);
}

static PsT ext64(Ctx *x, Val v) { return v.w == 64 ? v.t : ps_resize(&x->ps, v.t, 64, v.sgn); }

static PsT kid_at(Cfg *L, uint32_t n, uint32_t j) { return kid(L, n, j); }

static PsT zero64(Ctx *x) { return ps_bvc(&x->ps, 64, 0); }

static void widen2(Ctx *x, Val *a, Val *b)
{
    if (a->w < b->w) {
        a->t = ps_resize(&x->ps, a->t, b->w, a->sgn);
        a->w = b->w;
    } else if (b->w < a->w) {
        b->t = ps_resize(&x->ps, b->t, a->w, b->sgn);
        b->w = a->w;
    }
}

/* A checked operation: the goal g owed at loc, and the assumption that it holds afterwards on this path.  Every node that owes
 * something goes through here, and none runs in a spec (a spec's value has no path to owe on). */
static void check(Ctx *x, St *s, SrcLoc loc, const char *label, PsT g)
{
    if (x->inspec)
        unsup(x, "an operation that owes a proof, in a spec");
    add_goal(x, s, loc, label, g);
    push_hy(s, g);
}

static void access(Ctx *x, St *s, Val p, SrcLoc loc, bool write)
{
    const Alloc *a = &x->al.data[p.al];
    check(x, s, loc, fmt_a(x, write ? "bounds write %s" : "bounds read %s", sym_name(x, a->sym)), op2(x, PS_BVULT, p.t, a->len));
}

static Val ev_slice(Ctx *x, St *s, uint32_t n)
{
    Val v[6];
    PsT lo, hi, lo2, hi2, a, b, d, k, bound, eq;
    const Alloc *A, *B;
    char nm[24];
    int j;
    for (j = 0; j < 6; j++)
        v[j] = ev(x, s, kid(x->L, n, (uint32_t)j));
    if (v[0].k != V_PTR || v[3].k != V_PTR)
        return unsup(x, "a slice of something other than a pointer parameter");
    for (j = 0; j < 6; j++)
        if (j != 0 && j != 3)
            v[j] = bv(x, v[j]);
    A = &x->al.data[v[0].al];
    B = &x->al.data[v[3].al];
    if (A->w != B->w || A->sgn != B->sgn)
        return unsup(x, "slices of different element types");
    if (ps_at(&x->ps, v[0].t)->op != PS_BVC || ps_at(&x->ps, v[3].t)->op != PS_BVC ||
        ps_at(&x->ps, v[0].t)->k || ps_at(&x->ps, v[3].t)->k)
        return unsup(x, "a slice of an offset pointer");
    lo = ext64(x, v[1]); hi = ext64(x, v[2]); lo2 = ext64(x, v[4]); hi2 = ext64(x, v[5]);
    d = op2(x, PS_BVSUB, hi, lo);
    bound = op2(x, PS_BVULE, lo, hi);
    bound = andq(x, bound, op2(x, PS_BVULE, hi, A->len));
    bound = andq(x, bound, op2(x, PS_BVULE, lo2, hi2));
    bound = andq(x, bound, op2(x, PS_BVULE, hi2, B->len));
    bound = andq(x, bound, op2(x, PS_EQ, d, op2(x, PS_BVSUB, hi2, lo2)));
    snprintf(nm, sizeof nm, "k%u", x->nfresh++);
    k = ps_var(&x->ps, nm, PS_BV, 64);
    a = op2(x, PS_SEL, s->mem[v[0].al], op2(x, PS_BVADD, lo, k));
    b = op2(x, PS_SEL, s->mem[v[3].al], op2(x, PS_BVADD, lo2, k));
    eq = ps_forall(&x->ps, k, op2(x, PS_IMP, op2(x, PS_BVULT, k, d), op2(x, PS_EQ, a, b)));
    return mkv(V_BOOL, andq(x, bound, eq), 0, false);
}

static Val ev_arith(Ctx *x, int pun, Val a, Val b, TypeId ty)
{
    unsigned w;
    bool sg;
    int op;
    switch (pun) {
    case P_PLUS: op = PS_BVADD; break;
    case P_MINUS: op = PS_BVSUB; break;
    case P_STAR: op = PS_BVMUL; break;
    case P_AMP: op = PS_BVAND; break;
    case P_PIPE: op = PS_BVOR; break;
    default: op = PS_BVXOR; break;          /* P_CARET: the caller passes only these six */
    }
    if (x->inspec && (op == PS_BVAND || op == PS_BVOR || op == PS_BVXOR))
        return unsup(x, "a bitwise operator in a spec");
    if (x->inspec) {                        /* exact: signed 64 bits where no value can wrap, else an Int */
        if (a.k != V_INT && b.k != V_INT) {
            Val r;
            int64_t lo, hi;
            a = bv(x, a);
            b = bv(x, b);
            r = mkv(V_BV, op2(x, op, ext64(x, a), ext64(x, b)), 64, true);
            if (ps_range(&x->ps, r.t, &lo, &hi))
                return r;
        }
        return mkv(V_INT, op2(x, pun == P_PLUS ? PS_IADD : pun == P_MINUS ? PS_ISUB : PS_IMUL, ival(x, a), ival(x, b)), 0, true);
    }
    a = bv(x, a);
    b = bv(x, b);
    if (!int_ty(x, ty, &w, &sg) || a.w != w || b.w != w)
        return unsup(x, "arithmetic on mixed or unsupported widths");
    return mkv(V_BV, op2(x, op, a.t, b.t), w, sg);
}

/* a << b and a >> b: the count owes `b < W` (W the promoted left operand's width; a negative count reads as huge), judged at the
 * count's own width before it is resized to W, which is what the solver's shifts take.  A signed `<<` of a negative or
 * unrepresentable value is UB in C17 but wraps here, under the banner's "no signed arithmetic overflows"; a signed `>>` is
 * arithmetic (gcc's choice for a negative a). */
static Val ev_shift(Ctx *x, St *s, const TNode *t, Val a, Val b)
{
    unsigned w;
    bool sg;
    PsT cnt;
    a = bv(x, a);
    b = bv(x, b);
    if (!int_ty(x, t->ty, &w, &sg) || a.w != w)
        return unsup(x, "a shift of a mixed or unsupported width");
    if (ps_at(&x->ps, b.t)->op != PS_BVC || ps_at(&x->ps, b.t)->k >= w)
        check(x, s, t->loc, "shift count", op2(x, PS_BVULT, b.t, ps_bvc(&x->ps, b.w, w)));
    cnt = b.w == w ? b.t : ps_resize(&x->ps, b.t, w, false);
    return mkv(V_BV, op2(x, t->pun == P_SHL ? PS_BVSHL : sg ? PS_BVASHR : PS_BVLSHR, a.t, cnt), w, sg);
}

/* a / b and a % b: the divisor owes `b != 0`.  INT_MIN / -1 (and % -1) is UB in C17 but wraps here, under the banner's "no
 * signed arithmetic overflows"; the quotient truncates toward zero and the remainder has a's sign, as the solver's signed ones. */
static Val ev_div(Ctx *x, St *s, const TNode *t, Val a, Val b)
{
    unsigned w;
    bool sg;
    a = bv(x, a);
    b = bv(x, b);
    if (!int_ty(x, t->ty, &w, &sg) || a.w != w || b.w != w)
        return unsup(x, "a division of a mixed or unsupported width");
    if (ps_at(&x->ps, b.t)->op != PS_BVC || !ps_at(&x->ps, b.t)->k)
        check(x, s, t->loc, "divisor", notq(x, op2(x, PS_EQ, b.t, ps_bvc(&x->ps, w, 0))));
    return mkv(V_BV, op2(x, t->pun == P_SLASH ? (sg ? PS_BVSDIV : PS_BVUDIV) : sg ? PS_BVSREM : PS_BVUREM, a.t, b.t), w, sg);
}

static Val ev_cmp(Ctx *x, int pun, Val a, Val b)
{
    bool sg;
    PsT r;
    if (a.k == V_INT || b.k == V_INT) {     /* an exact Int value: both sides as Ints, so the signs cannot disagree */
        PsT ia = ival(x, a), ib = ival(x, b);
        switch (pun) {
        case P_EQEQ: r = op2(x, PS_EQ, ia, ib); break;
        case P_NE: r = notq(x, op2(x, PS_EQ, ia, ib)); break;
        case P_LT: r = op2(x, PS_ILT, ia, ib); break;
        case P_LE: r = op2(x, PS_ILE, ia, ib); break;
        case P_GT: r = op2(x, PS_ILT, ib, ia); break;
        default: r = op2(x, PS_ILE, ib, ia); break;
        }
        return mkv(V_BOOL, r, 0, false);
    }
    a = bv(x, a);
    b = bv(x, b);
    widen2(x, &a, &b);
    sg = a.sgn && b.sgn;
    switch (pun) {
    case P_EQEQ: r = op2(x, PS_EQ, a.t, b.t); break;
    case P_NE: r = notq(x, op2(x, PS_EQ, a.t, b.t)); break;
    case P_LT: r = op2(x, sg ? PS_BVSLT : PS_BVULT, a.t, b.t); break;
    case P_LE: r = op2(x, sg ? PS_BVSLE : PS_BVULE, a.t, b.t); break;
    case P_GT: r = op2(x, sg ? PS_BVSLT : PS_BVULT, b.t, a.t); break;
    default: r = op2(x, sg ? PS_BVSLE : PS_BVULE, b.t, a.t); break;
    }
    return mkv(V_BOOL, r, 0, false);
}

static Val ev_load(Ctx *x, St *s, uint32_t n)
{
    uint32_t lv = kid(x->L, n, 0);
    const TNode *t = nd(x->L, lv);
    if (t->op == TO_REG) {
        int i = slot_of(x, (uint32_t)t->val, true);
        return mkv(V_BV, s->loc[i], x->sl.data[i].w, x->sl.data[i].sgn);
    }
    if (t->op == TO_SYM) {
        int i = slot_of(x, t->sym, false), a;
        if (i >= 0)
            return mkv(V_BV, s->loc[i], x->sl.data[i].w, x->sl.data[i].sgn);
        a = alloc_of_sym(x, t->sym);
        if (a >= 0) {
            Val p = mkv(V_PTR, zero64(x), 64, false);
            p.al = a;
            return p;
        }
    } else if (t->op == TO_DEREF) {
        Val p = ev(x, s, kid(x->L, lv, 0));
        const Alloc *a;
        if (x->inspec)
            return unsup(x, "a load through a pointer in a spec");
        if (p.k != V_PTR)
            return unsup(x, "a dereference of a non-pointer");
        a = &x->al.data[p.al];
        if (nd(x->L, n)->ty && !(type_is_integer(&x->c->tt, nd(x->L, n)->ty) && int_bits(x->c, nd(x->L, n)->ty) <= a->w))
            return unsup(x, "an access of another element type");
        access(x, s, p, nd(x->L, lv)->loc, false);
        return mkv(V_BV, op2(x, PS_SEL, s->mem[p.al], p.t), a->w, a->sgn);
    }
    return unsup(x, "a load of a %s", opn[t->op]);
}

static Val ev_store(Ctx *x, St *s, uint32_t n)
{
    uint32_t lv = kid(x->L, n, 0);
    const TNode *t = nd(x->L, lv);
    Val v = bv(x, ev(x, s, kid(x->L, n, 1)));
    if (x->inspec)
        return unsup(x, "an assignment in a spec");
    if (t->op == TO_REG) {
        int i = slot_of(x, (uint32_t)t->val, true);
        if (v.w != x->sl.data[i].w)
            return unsup(x, "a store of another width");
        s->loc[i] = v.t;
        return v;
    }
    if (t->op == TO_SYM) {
        int i = slot_of(x, t->sym, false);
        if (i < 0 || x->sl.data[i].param)
            return unsup(x, "an assignment to a parameter or a pointer");
        if (v.w != x->sl.data[i].w)
            return unsup(x, "a store of another width");
        s->loc[i] = v.t;
        return v;
    }
    if (t->op == TO_DEREF) {
        Val p = ev(x, s, kid(x->L, lv, 0));
        if (p.k != V_PTR)
            return unsup(x, "a store through a non-pointer");
        if (v.w != x->al.data[p.al].w)
            return unsup(x, "a store of another element width");
        access(x, s, p, nd(x->L, lv)->loc, true);
        s->mem[p.al] = ps_store(&x->ps, s->mem[p.al], p.t, v.t);
        return v;
    }
    return unsup(x, "a store to a %s", opn[t->op]);
}

static Val ev(Ctx *x, St *s, uint32_t n)
{
    Cfg *L = x->L;
    const TNode *t = nd(L, n);
    unsigned w;
    bool sg;
    switch (t->op) {
    case TO_CONST:
        if (!int_ty(x, t->ty, &w, &sg))
            return unsup(x, "a constant of a non-integer type");
        return mkv(V_BV, ps_bvc(&x->ps, w, w == 64 ? (uint64_t)t->val : (uint64_t)t->val & ((1ull << w) - 1)), w, sg);
    case TO_LOAD: return ev_load(x, s, n);
    case TO_STORE: return ev_store(x, s, n);
    case TO_POST: {
        const TNode *st = nd(L, kid(L, n, 0)), *lv;
        int i;
        if (st->op != TO_STORE || (lv = nd(L, kid_at(L, kid(L, n, 0), 0)))->op != TO_SYM || (i = slot_of(x, lv->sym, false)) < 0)
            return unsup(x, "a post-increment of something but a local");
        {
            Val old = mkv(V_BV, s->loc[i], x->sl.data[i].w, x->sl.data[i].sgn);
            ev(x, s, kid(L, n, 0));
            return old;
        }
    }
    case TO_CAST: {
        Val a = ev(x, s, kid(L, n, 0));
        if (tkind(x->c, t->ty) == TY_BOOL)
            return boolv(x, t->ty, cnd(x, a));
        if (is_ptr(x->c, t->ty)) {
            if (a.k != V_PTR)
                return unsup(x, "a cast to a pointer");
            return a;
        }
        if (!int_ty(x, t->ty, &w, &sg))
            return unsup(x, "a cast to a type outside the subset");
        if (a.k == V_INT)               /* a conversion (modular in C) of an exact Int has no image: the usual arithmetic conversions land here */
            return unsup(x, "a conversion of an exact spec value beyond 64 bits");
        a = bv(x, a);
        if (w != a.w)
            a.t = ps_resize(&x->ps, a.t, w, a.sgn);
        a.w = (uint8_t)w;
        a.sgn = sg;
        return a;
    }
    case TO_UNOP: {
        Val a = ev(x, s, kid(L, n, 0));
        if (t->pun == P_BANG)
            return boolv(x, t->ty, notq(x, cnd(x, a)));
        if (x->inspec && a.k == V_INT) {
            if (t->pun == P_PLUS)
                return a;
            if (t->pun == P_MINUS)
                return mkv(V_INT, op2(x, PS_ISUB, ps_intc(&x->ps, 0), a.t), 0, true);
        }
        a = bv(x, a);
        if (t->pun == P_PLUS)
            return a;
        if (t->pun == P_MINUS) {
            if (x->inspec) {                /* exact, as ev_arith: 0 - a over signed 64 bits where it cannot wrap, else an Int */
                Val r = mkv(V_BV, op2(x, PS_BVSUB, ps_bvc(&x->ps, 64, 0), ext64(x, a)), 64, true);
                int64_t lo, hi;
                if (ps_range(&x->ps, r.t, &lo, &hi))
                    return r;
                return mkv(V_INT, op2(x, PS_ISUB, ps_intc(&x->ps, 0), ival(x, a)), 0, true);
            }
            a.t = op2(x, PS_BVSUB, ps_bvc(&x->ps, a.w, 0), a.t);
            return a;
        }
        if (t->pun == P_TILDE) {            /* ~a is 2^w - 1 - a at a's (promoted) width and sign */
            if (x->inspec)
                return unsup(x, "a bitwise operator in a spec");
            a.t = op2(x, PS_BVSUB, ps_bvc(&x->ps, a.w, ~UINT64_C(0)), a.t);
            return a;
        }
        return unsup(x, "the unary operator %s", punct_spelling[t->pun]);
    }
    case TO_BINOP: {
        Val a, b;
        bool sh = t->pun == P_SHL || t->pun == P_SHR, dv = t->pun == P_SLASH || t->pun == P_PERCENT;
        if (!sh && !dv && t->pun != P_PLUS && t->pun != P_MINUS && t->pun != P_STAR && t->pun != P_AMP && t->pun != P_PIPE && t->pun != P_CARET)
            return unsup(x, "the operator %s", punct_spelling[t->pun]);
        if ((sh || dv) && x->inspec)
            return unsup(x, "the operator %s", punct_spelling[t->pun]);
        a = ev(x, s, kid(L, n, 0));
        b = ev(x, s, kid(L, n, 1));
        return sh ? ev_shift(x, s, t, a, b) : dv ? ev_div(x, s, t, a, b) : ev_arith(x, t->pun, a, b, t->ty);
    }
    case TO_CMP: {
        Val a = ev(x, s, kid(L, n, 0)), b = ev(x, s, kid(L, n, 1));
        if (a.k == V_PTR || b.k == V_PTR)
            return unsup(x, "a pointer comparison");
        a = ev_cmp(x, t->pun, a, b);
        return boolv(x, t->ty, a.t);
    }
    case TO_LOGAND: case TO_LOGOR: {            /* code's are lowered to branches (T8); only a spec's reach here, and a spec owes nothing */
        PsT a = cnd(x, ev(x, s, kid(L, n, 0))), b = cnd(x, ev(x, s, kid(L, n, 1)));
        return boolv(x, t->ty, op2(x, t->op == TO_LOGAND ? PS_AND : PS_OR, a, b));
    }
    case TO_PTRADD: {
        Val p = ev(x, s, kid(L, n, 0)), i = bv(x, ev(x, s, kid(L, n, 1)));
        if (p.k != V_PTR)
            return unsup(x, "pointer arithmetic on a non-parameter");
        if ((uint64_t)t->val != x->al.data[p.al].w / 8u)
            return unsup(x, "pointer arithmetic with another element size");
        p.t = op2(x, PS_BVADD, p.t, ext64(x, i));
        return p;
    }
    case TO_RESULT:
        if (x->ret.k == V_PTR)
            return unsup(x, "return of a pointer in an ensures");
        return x->ret;
    case TO_LEN: {
        Val p = ev(x, s, kid(L, n, 0));
        if (p.k != V_PTR)
            return unsup(x, "$len of something but a pointer parameter");
        return mkv(V_BV, x->al.data[p.al].len, 64, false);
    }
    case TO_SLICEEQ: return ev_slice(x, s, n);
    default: return unsup(x, "the %s operation", opn[t->op]);
    }
}

/* ---- the graph ---- */

static unsigned succs(Ctx *x, uint32_t b, uint32_t out[2])
{
    const CBlk *B = &x->L->b.data[b];
    switch (B->term) {
    case TK_JMP: out[0] = B->a; return 1;
    case TK_BR: out[0] = B->a; out[1] = B->b; return 2;
    case TK_RET: return 0;
    default: unsup(x, "a switch, computed goto or open block"); return 0;
    }
}

/* Cut points (targets of retreating edges) and each one's natural loop. */
static void find_loops(Ctx *x)
{
    Cfg *L = x->L;
    size_t pos, i, j;
    VEC(uint32_t) es = {0}, et = {0};
    for (pos = 0; pos < L->npl; pos++) {         /* before any vector is live: succs may give up */
        uint32_t t[2];
        succs(x, x->ord[pos], t);
    }
    for (pos = 0; pos < L->npl; pos++) {
        uint32_t b = x->ord[pos], t[2];
        unsigned k = succs(x, b, t), q;
        for (q = 0; q < k; q++) {
            vec_push(&es, b);
            vec_push(&et, t[q]);
        }
    }
    x->nblk = (uint32_t)L->b.len;
    x->cut = xa(x, x->nblk);
    x->queued = xa(x, x->nblk);
    x->body = xa(x, (size_t)x->nblk * x->nblk);
    for (i = 0; i < es.len; i++)
        if (L->b.data[et.data[i]].pos <= L->b.data[es.data[i]].pos)
            x->cut[et.data[i]] = 1;
    for (j = 0; j < x->nblk; j++) {
        uint8_t *in = x->body + j * x->nblk;
        VEC(uint32_t) stack = {0};
        if (!x->cut[j])
            continue;
        in[j] = 1;
        for (i = 0; i < es.len; i++)
            if (et.data[i] == j && L->b.data[es.data[i]].pos >= L->b.data[j].pos && !in[es.data[i]]) {
                in[es.data[i]] = 1;
                vec_push(&stack, es.data[i]);
            }
        while (stack.len) {
            uint32_t m = stack.data[--stack.len];
            for (i = 0; i < es.len; i++)
                if (et.data[i] == m && !in[es.data[i]]) {
                    in[es.data[i]] = 1;
                    vec_push(&stack, es.data[i]);
                }
        }
        vec_free(&stack);
        if (in[x->ord[0]] && x->ord[0] != j) {
            vec_free(&es);
            vec_free(&et);
            unsup(x, "a loop with more than one entry");
        }
    }
    vec_free(&es);
    vec_free(&et);
}

static size_t body_size(Ctx *x, uint32_t c)
{
    size_t n = 0, i;
    for (i = 0; i < x->nblk; i++)
        n += x->body[(size_t)c * x->nblk + i];
    return n;
}

/* Sorts the specs: requires and ensures lead the entry block, an invariant belongs to its innermost loop. */
static void collect_specs(Ctx *x)
{
    Cfg *L = x->L;
    size_t pos, i;
    for (pos = 0; pos < L->npl; pos++) {
        uint32_t b = x->ord[pos];
        const CBlk *B = &L->b.data[b];
        for (i = 0; i < B->st.len; i++) {
            uint32_t n = B->st.data[i];
            int kind;
            if (nd(L, n)->op != TO_SPEC)
                continue;
            kind = (int)nd(L, n)->val;
            if (kind == SPEC_INVARIANT) {
                SpecAt sa;
                uint32_t c, best = TN;
                for (c = 0; c < x->nblk; c++)
                    if (x->cut[c] && x->body[(size_t)c * x->nblk + b] && (best == TN || body_size(x, c) < body_size(x, best)))
                        best = c;
                if (best == TN)
                    unsup(x, "an invariant outside a loop");
                sa.cut = best; sa.node = n;
                vec_push(&x->inv, sa);
            } else if ((kind == SPEC_REQUIRES || kind == SPEC_ENSURES) && pos == 0) {
                vec_push(kind == SPEC_REQUIRES ? &x->req : &x->ens, n);
            } else {
                unsup(x, "a contract that is not at the start of the function");
            }
        }
    }
}

static PsT spec_term(Ctx *x, St *s, uint32_t spec)
{
    PsT r;
    x->inspec = true;
    r = cnd(x, ev(x, s, kid(x->L, spec, 0)));
    x->inspec = false;
    return r;
}

static void arrive(Ctx *x, St *s, uint32_t t, uint32_t from);

/* The states that reached one block, as one: after the hypotheses they share, each path's own are R_i, and the join assumes
 * their disjunction; a slot or allocation that differs is `ite(R_0, v_0, ite(R_1, v_1, ... v_n))` (the R_i exclude each other:
 * two paths part at a branch, whose condition or its negation is among their own hypotheses). */
static St *merge(Ctx *x, St *list)
{
    size_t n = 0, p, i, k;
    St *q, **v, *r;
    PsT *R, dis;
    for (q = list; q; q = q->next)
        n++;
    if (n == 1)
        return list;
    v = xa(x, n * sizeof *v);
    R = xa(x, n * sizeof *R);
    for (q = list, i = 0; q; q = q->next)
        v[i++] = q;
    for (p = 0; p < v[0]->hy.len; p++) {
        bool same = true;
        for (i = 1; i < n; i++)
            same &= p < v[i]->hy.len && v[i]->hy.data[p] == v[0]->hy.data[p];
        if (!same)
            break;
    }
    for (i = 0; i < n; i++) {
        R[i] = and_all(x, v[i]->hy.data + p, v[i]->hy.len - p);
        if (!R[i])
            unsup(x, "a join of paths with nothing between them");
    }
    dis = R[0];
    for (i = 1; i < n; i++)
        dis = op2(x, PS_OR, dis, R[i]);
    r = st_copy(x, v[0]);
    r->hy.len = p;
    push_hy(r, dis);
    for (k = 0; k < x->sl.len; k++) {
        PsT val = v[n - 1]->loc[k];
        bool same = true;
        for (i = 0; i + 1 < n; i++)
            same &= v[i]->loc[k] == val;
        if (!same)
            for (i = n - 1; i-- > 0;)
                val = ps_ite(&x->ps, R[i], v[i]->loc[k], val);
        r->loc[k] = val;
    }
    for (k = 0; k < x->al.len; k++) {
        PsT val = v[n - 1]->mem[k];
        bool same = true;
        for (i = 0; i + 1 < n; i++)
            same &= v[i]->mem[k] == val;
        if (!same)
            for (i = n - 1; i-- > 0;)
                val = ps_ite(&x->ps, R[i], v[i]->mem[k], val);
        r->mem[k] = val;
    }
    return r;
}

static void do_stmt(Ctx *x, St *s, uint32_t n)
{
    Cfg *L = x->L;
    switch (nd(L, n)->op) {
    case TO_EXPRSTMT: ev(x, s, kid(L, n, 0)); break;
    case TO_LOCAL: {            /* `T x = e;` stores e; a declaration alone leaves x free */
        int sl = slot_of(x, nd(L, n)->sym, false);
        if (nd(L, n)->nkids == 1 && sl >= 0) {
            Val v = bv(x, ev(x, s, kid(L, n, 0)));
            if (v.w != x->sl.data[sl].w)
                unsup(x, "an initializer of another width");
            s->loc[sl] = v.t;
        }
        break;
    }
    case TO_SPEC: case TO_NOP: break;
    default: unsup(x, "the statement %s", opn[nd(L, n)->op]);
    }
}

static void do_term(Ctx *x, St *s, uint32_t b)
{
    Cfg *L = x->L;
    const CBlk *B = &L->b.data[b];
    switch (B->term) {
    case TK_JMP: arrive(x, s, B->a, b); break;
    case TK_BR: {
        PsT c = cnd(x, ev(x, s, B->val));
        St *s2;
        s2 = st_copy(x, s);
        push_hy(s, c);
        push_hy(s2, notq(x, c));
        arrive(x, s, B->a, b);
        arrive(x, s2, B->b, b);
        break;
    }
    case TK_RET: {
        size_t k;
        x->ret = mkv(V_BV, 0, 0, false);
        if (B->val != TN)
            x->ret = ev(x, s, B->val);
        for (k = 0; k < x->ens.len; k++)
            add_goal(x, s, nd(L, x->ens.data[k])->loc, "ensures", spec_term(x, s, x->ens.data[k]));
        break;
    }
    default: unsup(x, "a switch, computed goto or open block");
    }
}

/* Runs f; a refusal inside it is noted and ends only that step, so the run goes on and lists every refusal it can reach (the
 * function is unsupported at the end and no goal is proved).  A refused statement is skipped and a refused terminator ends
 * its path: what lies past a refused branch condition is not seen. */
static void guard(Ctx *x, void (*f)(Ctx *, St *, uint32_t), St *s, uint32_t n)
{
    jmp_buf save;
    memcpy(&save, &x->jb, sizeof save);
    if (setjmp(x->jb))
        note(x, "%s", x->why);
    else
        f(x, s, n);
    memcpy(&x->jb, &save, sizeof save);
}

static void run_block(Ctx *x, St *s, uint32_t b)
{
    const CBlk *B = &x->L->b.data[b];
    size_t i;
    for (i = 0; i < B->st.len; i++)
        guard(x, do_stmt, s, B->st.data[i]);
    guard(x, do_term, s, b);
}

static void arrive(Ctx *x, St *s, uint32_t t, uint32_t from)
{
    if (!x->cut[t]) {
        s->next = x->pend[t];
        x->pend[t] = s;
        return;
    }
    {
        bool back = from != TN && x->body[(size_t)t * x->nblk + from];
        size_t i;
        for (i = 0; i < x->inv.len; i++)
            if (x->inv.data[i].cut == t)
                add_goal(x, s, nd(x->L, x->inv.data[i].node)->loc,
                         back ? "invariant preserved" : "invariant holds on entry",
                         spec_term(x, s, x->inv.data[i].node));
        if (!x->queued[t]) {
            Region r;
            x->queued[t] = 1;
            r.blk = t; r.base = NULL; r.nbase = 0;
            vec_push(&x->regs, r);
        }
    }
}

/* ---- the run ---- */

static void put_loc(Checker *c, FILE *out, SrcLoc loc)
{
    SrcFile *f = srcmgr_file_of(c->sm, loc);
    uint32_t line = 0, col = 0;
    if (f)
        srcmgr_linecol(f, loc, &line, &col);
    fprintf(out, "%s:%u:%u", f ? f->name : "?", line, col);
}

/* A `sat` goal's counterexample, from z3's `((name value) ...)`: the parameters (p<slot>_<name>, read at their own width and sign) and
 * the lengths of the pointer parameters' allocations (len<alloc>, as $len(name)); locals and registers are the path's, not an input's. */
static void put_model(Ctx *x, FILE *out, const char *m)
{
    bool first = true;
    while (m && *m && *m != '(') m++;
    if (m) m++;
    while (m && *m) {
        const char *nm, *v, *e;
        char name[64];
        size_t k;
        unsigned long long u;
        unsigned bits;
        while (*m == ' ' || *m == '\n' || *m == '\r') m++;
        if (*m != '(') break;
        nm = ++m;
        while (*m && *m != ' ') m++;
        k = (size_t)(m - nm);
        if (k >= sizeof name || *m != ' ') break;
        memcpy(name, nm, k);
        name[k] = 0;
        v = ++m;
        while (*m && *m != ')') m++;
        e = m;
        if (*m) m++;
        if (e - v < 3 || v[0] != '#' || (v[1] != 'x' && v[1] != 'b')) continue;
        u = strtoull(v + 2, NULL, v[1] == 'x' ? 16 : 2);
        bits = (unsigned)(e - v - 2) * (v[1] == 'x' ? 4 : 1);
        if (name[0] == 'p' && name[1] >= '0' && name[1] <= '9') {
            char *us;
            size_t i = strtoul(name + 1, &us, 10);
            if (*us != '_' || i >= x->sl.len || !x->sl.data[i].param) continue;
            fprintf(out, "%s%s = ", first ? "      with " : ", ", sym_name(x, x->sl.data[i].sym));
            if (!x->sl.data[i].sgn)
                fprintf(out, "%llu", u);
            else {
                if (bits < 64 && (u >> (bits - 1) & 1))
                    u |= ~0ULL << bits;
                fprintf(out, "%lld", (long long)u);
            }
        } else if (!strncmp(name, "len", 3) && name[3] >= '0' && name[3] <= '9') {
            size_t i = strtoul(name + 3, NULL, 10);
            if (i >= x->al.len) continue;
            fprintf(out, "%s$len(%s) = %llu", first ? "      with " : ", ", sym_name(x, x->al.data[i].sym), u);
        } else
            continue;
        first = false;
    }
    if (!first) fputc('\n', out);
}

static void analyse(Ctx *x, PsSolver *sv, FILE *out)
{
    Cfg *L = x->L;
    size_t i, r;
    char nm[48];
    scan_syms(x);
    for (i = 0; i < x->al.len; i++) {
        Alloc *a = &x->al.data[i];
        snprintf(nm, sizeof nm, "len%zu", i);
        a->len = ps_var(&x->ps, nm, PS_BV, 64);
        snprintf(nm, sizeof nm, "M%zu", i);
        a->mem0 = ps_var(&x->ps, nm, PS_ARR, a->w);
    }
    find_loops(x);
    x->pend = xa(x, (size_t)x->nblk * sizeof *x->pend);
    collect_specs(x);
    {
        Region r0;
        r0.blk = TN; r0.base = NULL; r0.nbase = 0;
        vec_push(&x->regs, r0);
    }
    for (r = 0; r < x->regs.len; r++) {
        St *s;
        size_t g0 = x->goals.len, k;
        x->cur = (unsigned)r;
        x->base.len = 0;
        s = st_init(x, (unsigned)r);
        if (r == 0) {
            for (k = 0; k < x->req.len; k++)
                vec_push(&x->reqt, spec_term(x, s, x->req.data[k]));
        }
        for (k = 0; k < x->reqt.len; k++)
            vec_push(&x->base, x->reqt.data[k]);
        if (r > 0)
            for (k = 0; k < x->inv.len; k++)
                if (x->inv.data[k].cut == x->regs.data[r].blk)
                    vec_push(&x->base, spec_term(x, s, x->inv.data[k].node));
        if (r == 0)
            arrive(x, s, x->ord[0], TN);
        else
            x->pend[x->regs.data[r].blk] = s;
        for (k = 0; k < L->npl; k++) {          /* the blocks in placed order: a block's forward predecessors come first */
            uint32_t b = x->ord[k];
            St *w = x->pend[b];
            if (w) {
                x->pend[b] = NULL;
                run_block(x, merge(x, w), b);
            }
        }
        for (k = g0; k < x->goals.len && !x->refs[0]; k++) {
            const Goal *g = &x->goals.data[k];
            int res = ps_prove(sv, &x->ps, x->base.data, x->base.len, g->conj, RLIMIT);
            const char *st = res == PS_VALID ? "proved" : res == PS_INVALID ? "not proved (sat)"
                           : res == PS_UNKNOWN ? "not proved (unknown)" : "not proved (solver error)";
            fputs("  ", out);
            put_loc(x->c, out, g->loc);
            fprintf(out, "  %-22s %s\n", st, g->label);
            if (res == PS_INVALID)
                put_model(x, out, ps_model(sv));
            if (res == PS_VALID)
                ++x->proved;
            else
                ++x->bad;
        }
    }
    if (x->refs[0]) {
        snprintf(x->why, sizeof x->why, "%s", x->refs);
        longjmp(x->jb, 1);
    }
    (void)L;
}

void prove_func(Cfg *L, const uint32_t *ord, FILE *out)
{
    Ctx x;
    PsSolver *sv;
    char err[200];
    volatile unsigned unsupported = 0;
    size_t i;
    const char *fn = L->e->fsym ? cident(L->e->c, csym(L->e->c, L->e->fsym)->name) : "?";
    memset(&x, 0, sizeof x);
    x.L = L;
    x.c = L->e->c;
    x.ord = ord;
    sv = ps_open("z3 -in -smt2", err, sizeof err);
    if (!sv) {
        fprintf(out, "%s: unsupported: no solver: %s\n", fn, err);
        unsupported = 1;
    } else {
        FILE *buf = tmpfile();
        long len;
        if (!buf)
            buf = out;
        if (setjmp(x.jb)) {
            if (buf != out)
                fclose(buf);
            fprintf(out, "%s: unsupported: %s\n", fn, x.why);
            unsupported = 1;
        } else {
            analyse(&x, sv, buf);
            if (buf != out) {
                char chunk[512];
                size_t n;
                len = ftell(buf);
                (void)len;
                rewind(buf);
                fprintf(out, "%s: assuming pointer parameters are distinct allocations; proved provided no signed arithmetic overflows\n", fn);
                while ((n = fread(chunk, 1, sizeof chunk, buf)) > 0)
                    fwrite(chunk, 1, n, out);
                fclose(buf);
            }
            fprintf(out, "%s: %u proved, %u not proved, 0 unsupported\n", fn, x.proved, x.bad);
        }
        ps_close(sv);
    }
    if ((x.bad || unsupported) && x.c->opt.tast_bad)
        ++*x.c->opt.tast_bad;
    for (i = 0; i < x.sts.len; i++)
        vec_free(&x.sts.data[i]->hy);
    vec_free(&x.sts);
    vec_free(&x.base);
    for (i = 0; i < x.blobs.len; i++)
        free(x.blobs.data[i]);
    vec_free(&x.blobs);
    ps_free(&x.ps);
    vec_free(&x.sl); vec_free(&x.al); vec_free(&x.inv); vec_free(&x.ens); vec_free(&x.req);
    vec_free(&x.reqt); vec_free(&x.goals); vec_free(&x.regs);
}
