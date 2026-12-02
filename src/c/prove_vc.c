/* prove_vc.c - the evaluator of --prove: one TNode of a function's Cfg to a solver term, with the goals its operation
 * owes (docs/PROVE_OBLIGATIONS_DESIGN.md). */
#include "c/prove_int.h"

/* ---- expressions ---- */


PsT cnd(Ctx *x, Val v)
{
    if (v.k == V_BOOL)
        return v.t;
    if (v.k == V_VOID)
        unsup(x, "the value of a void call");
    if (v.k == V_PTR)
        return notq(x, ptr_isnull(x, v));
    if (v.k == V_INT)
        return notq(x, op2(x, PS_EQ, v.t, ps_intc(&x->ps, 0)));
    return notq(x, op2(x, PS_EQ, v.t, ps_bvc(&x->ps, v.w, 0)));
}

Val bv(Ctx *x, Val v)
{
    if (v.k == V_VOID)
        return unsup(x, "the value of a void call");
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

/* Is p a constant offset inside a local object?  It owes no bounds goal (the term DAG does not fold, so the solver would be asked). */
static bool in_object(Ctx *x, Val p)
{
    int64_t lo, hi;
    uint64_t n = x->al.data[p.al].nelem;
    return n && ps_range(&x->ps, p.t, &lo, &hi) && lo == hi && lo >= 0 && (uint64_t)lo < n;
}

/* The pointer a field chain's base d reads through: a dereference's pointer, or a local object itself (its allocation at offset 0). */
static Val chain_base(Ctx *x, St *s, uint32_t d)
{
    Val p;
    if (nd(x->L, d)->op == TO_DEREF)
        return ev(x, s, kid(x->L, d, 0));
    p = mkv(V_PTR, zero64(x), 64, false);
    p.al = obj_base(x, d);
    return p;
}

static void access(Ctx *x, St *s, Val p, SrcLoc loc, bool write)
{
    const Alloc *a = &x->al.data[p.al];
    if (in_object(x, p))
        return;
    check(x, s, loc, fmt_a(x, write ? "bounds write %s" : "bounds read %s", a->name), op2(x, PS_BVULT, p.t, a->len));
}

static Val ev_slice(Ctx *x, St *s, uint32_t n)
{
    Val v[6];
    PsT lo, hi, lo2, hi2, a, b, d, k, bound, eq;
    const Alloc *A, *B;
    const FArr *FA, *FB;
    char nm[24];
    int j;
    for (j = 0; j < 6; j++)
        v[j] = ev(x, s, kid(x->L, n, (uint32_t)j));
    if (v[0].k != V_PTR || v[3].k != V_PTR)
        return unsup(x, "a slice of something other than a pointer parameter");
    for (j = 0; j < 6; j++)
        if (j != 0 && j != 3)
            v[j] = bv(x, v[j]);
    if (x->al.data[v[0].al].rec || x->al.data[v[3].al].rec)
        return unsup(x, "a slice of a struct allocation");
    A = &x->al.data[v[0].al];
    B = &x->al.data[v[3].al];
    FA = &x->fa.data[farr_of(x, v[0].al, 0)];
    FB = &x->fa.data[farr_of(x, v[3].al, 0)];
    if (FA->w != FB->w || FA->sgn != FB->sgn)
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
    a = op2(x, PS_SEL, s->mem[farr_of(x, v[0].al, 0)], op2(x, PS_BVADD, lo, k));
    b = op2(x, PS_SEL, s->mem[farr_of(x, v[3].al, 0)], op2(x, PS_BVADD, lo2, k));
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

/* The pointer the field chain fld ends at a dereference of (d is that dereference, off the chain's byte offset): a V_PTR to an
 * allocation whose element type is d's.  The front half of a field access, shared with an interior address passed to a call. */
static Val field_base(Ctx *x, St *s, uint32_t fld, uint32_t *d, uint32_t *off)
{
    const char *why;
    Val p;
    if (!field_chain(x, fld, d, off, &why))
        return unsup(x, "%s", why);
    p = chain_base(x, s, *d);
    if (p.k != V_PTR)
        return unsup(x, "a dereference of a non-pointer");
    if (!ptr_compatible(x, p.al, nd(x->L, *d)->ty, NULL))
        return unsup(x, "an access of another element type");
    return p;
}

/* The pointer and integer array that field access fld (a chain of fields ending at a dereference) reads or writes.  An access at a
 * constant offset 0 owes no bounds goal (a struct pointer parameter has at least one element; an alias of it is that same allocation); `p[i].f` and `(p+k)->f` owe
 * theirs through `access`. */
static Val field_access(Ctx *x, St *s, uint32_t fld, int *f, bool write)
{
    uint32_t d, off;
    Val p = field_base(x, s, fld, &d, &off);
    if (type_is_record(&x->c->tt, nd(x->L, fld)->ty) || tkind(x->c, nd(x->L, fld)->ty) == TY_ARRAY)
        return unsup(x, "a struct copy");         /* it would move the pointers inside */
    *f = farr_of(x, p.al, off);
    if (!is_const0(x, p.t) || !param_rec(x, p.al))
        access(x, s, p, nd(x->L, d)->loc, write);
    return p;
}

/* The load ld of a pointer field: a static pointer to the path allocation of the field of the struct its parent pointer addresses
 * (it reads no state).  Only the first element of the parent's allocation has one: `s[1].d` and `(c+1)->p` refuse. */
static Val path_load(Ctx *x, St *s, uint32_t ld)
{
    uint32_t fld = kid(x->L, ld, 0), d, off;
    const char *why;
    Val p, r;
    int a;
    if (x->args)
        return unsup(x, "a pointer field named by a callee's contract");
    if (!field_chain(x, fld, &d, &off, &why))
        return unsup(x, "%s", why);
    p = chain_base(x, s, d);
    if (p.k != V_PTR)
        return unsup(x, "a dereference of a non-pointer");
    if (!is_const0(x, p.t))
        return unsup(x, "a pointer field of an indexed element");
    if (x->al.data[p.al].rec != (type_is_record(&x->c->tt, nd(x->L, d)->ty) ? type_record(&x->c->tt, nd(x->L, d)->ty)->ty : 0))
        return unsup(x, "a pointer field through a pointer of another struct type");
    a = path_find(x, p.al, off);
    if (a < 0)
        return unsup(x, "a pointer field that is not one of the pointer's allocations");
    if (!param_rec(x, p.al) && !in_object(x, p)) {      /* the parent is itself a path: its first element is not assumed to exist */
        if (x->inspec)
            return unsup(x, "a pointer field of a pointer field in a spec");
        check(x, s, nd(x->L, ld)->loc, fmt_a(x, "valid pointer for %s", x->al.data[p.al].name), op2(x, PS_BVULT, p.t, x->al.data[p.al].len));
    }
    r = mkv(V_PTR, zero64(x), 64, false);
    r.al = a;
    return r;
}

/* The value of the pointer entry (offset slot) i: its allocation and its current offset.  An invariant or spec may not name an entry whose allocation a call or a path makes: the site's length is one symbol across the instances a loop reassigns.
 * A stale entry (no term: it may hold an earlier instance of an allocation the loop makes anew, stale_carried in prove_run.c) refuses. */
static Val ptr_entry(Ctx *x, St *s, int i)
{
    Val p = mkv(V_PTR, s->loc[i], 64, false);
    int a = x->sl.data[i].al;
    if (!s->loc[i])
        return unsup(x, "a pointer local or register read in a loop before its reassignment, over an allocation a loop makes anew");
    if (x->inspec && (x->al.data[a].parent >= 0 || x->al.data[a].parent == PAR_LOCAL))
        return unsup(x, "a spec that names a reassigned pointer whose allocation is a call result or a path");
    p.al = a;
    return p;
}

static Val ev_load(Ctx *x, St *s, uint32_t n)
{
    uint32_t lv = kid(x->L, n, 0);
    const TNode *t = nd(x->L, lv);
    if (t->op == TO_REG) {
        int i = slot_of(x, (uint32_t)t->val, true);
        if (i < 0) {
            int pi = pslot_of(x, (uint32_t)t->val, true);
            if (pi < 0)
                return unsup(x, "a register of a type outside the subset");
            return ptr_entry(x, s, pi);
        }
        return mkv(V_BV, s->loc[i], x->sl.data[i].w, x->sl.data[i].sgn);
    }
    if (t->op == TO_SYM && x->args) {           /* a callee's spec at a call: its parameter is the argument at that position */
        size_t j;
        for (j = 0; j < x->pool->psym.len; j++)
            if (x->pool->psym.data[j] == t->sym && t->sym != SYM_NONE)
                return x->args[j];
        return unsup(x, "a spec of the callee that names something but a parameter");
    }
    if (t->op == TO_SYM) {
        int i = slot_of(x, t->sym, false), a;
        if (i >= 0)
            return mkv(V_BV, s->loc[i], x->sl.data[i].w, x->sl.data[i].sgn);
        if ((a = pslot_of(x, t->sym, false)) >= 0)
            return ptr_entry(x, s, a);
        a = alloc_of_sym(x, t->sym);
        if (a >= 0 && !is_ptr(x->c, nd(x->L, n)->ty))
            return unsup(x, "a struct or array by value");
        if (a >= 0) {
            Val p = mkv(V_PTR, zero64(x), 64, false);
            p.al = a;
            return p;
        }
    } else if (t->op == TO_DEREF) {
        Val p = ev(x, s, kid(x->L, lv, 0));
        const FArr *a;
        const char *why;
        int f, ea;
        bool sg;
        if (x->inspec)
            return unsup(x, "a load through a pointer in a spec");
        if ((why = qual_why(x, nd(x->L, lv)->ty, false)))
            return unsup(x, "%s", why);
        if (p.k != V_PTR)
            return unsup(x, "a dereference of a non-pointer");
        if (x->al.data[p.al].rec)
            return unsup(x, "a dereference or view of a struct allocation");
        if (is_ptr(x->c, nd(x->L, n)->ty) && (ea = path_find(x, p.al, lv)) >= 0) {      /* an element of an array of pointers: the path allocation of this load site (it reads no state) */
            Val r = mkv(V_PTR, zero64(x), 64, false);
            access(x, s, p, nd(x->L, lv)->loc, false);
            r.al = ea;
            return r;
        }
        f = farr_of(x, p.al, 0);
        a = &x->fa.data[f];
        sg = a->sgn;
        if (nd(x->L, n)->ty && !ptr_compatible(x, p.al, nd(x->L, n)->ty, &sg))
            return unsup(x, "an access of another element type");
        access(x, s, p, nd(x->L, lv)->loc, false);
        return mkv(V_BV, op2(x, PS_SEL, s->mem[f], p.t), a->w, sg);
    } else if (t->op == TO_FIELD) {
        int f;
        Val p;
        if (is_ptr(x->c, nd(x->L, n)->ty))
            return path_load(x, s, n);
        p = field_access(x, s, lv, &f, false);
        return mkv(V_BV, op2(x, PS_SEL, s->mem[f], p.t), x->fa.data[f].w, x->fa.data[f].sgn);
    }
    return unsup(x, "a load of a %s", opn[t->op]);
}

static Val ev_store(Ctx *x, St *s, uint32_t n)
{
    uint32_t lv = kid(x->L, n, 0);
    const TNode *t = nd(x->L, lv);
    Val v = ev(x, s, kid(x->L, n, 1));
    int pi;
    if (x->inspec)
        return unsup(x, "an assignment in a spec");
    if ((t->op == TO_REG || t->op == TO_SYM) && (pi = pslot_of(x, t->op == TO_REG ? (uint32_t)t->val : t->sym, t->op == TO_REG)) >= 0) {      /* a pointer entry: the value must be a pointer into its allocation */
        if (v.k != V_PTR)
            return unsup(x, "a pointer assigned a non-pointer (NULL or an integer)");
        if (v.al != x->sl.data[pi].al)
            return unsup(x, "a pointer that is assigned two allocations");
        s->loc[pi] = v.t;
        return v;
    }
    v = bv(x, v);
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
        const char *why = qual_why(x, nd(x->L, lv)->ty, false);
        int f;
        if (why)
            return unsup(x, "%s", why);
        if (p.k != V_PTR)
            return unsup(x, "a store through a non-pointer");
        if (x->al.data[p.al].rec)
            return unsup(x, "a store through a view of a struct allocation");
        f = farr_of(x, p.al, 0);
        if (v.w != x->fa.data[f].w || (nd(x->L, lv)->ty && !ptr_compatible(x, p.al, nd(x->L, lv)->ty, NULL)))
            return unsup(x, "a store of another element width");
        access(x, s, p, nd(x->L, lv)->loc, true);
        s->mem[f] = ps_store(&x->ps, s->mem[f], p.t, v.t);
        return v;
    }
    if (t->op == TO_FIELD) {
        int f;
        Val p = field_access(x, s, lv, &f, true);
        if (v.w != x->fa.data[f].w)
            return unsup(x, "a store of another element width");
        s->mem[f] = ps_store(&x->ps, s->mem[f], p.t, v.t);
        return v;
    }
    return unsup(x, "a store to a %s", opn[t->op]);
}

/* ---- calls (T7) ---- */

/* What evaluating the subtree of n may do to memory or read from it: a call, a store (a post-increment holds one), a load through a pointer. */
unsigned effects(Ctx *x, uint32_t n)
{
    const TNode *t = nd(x->L, n);
    unsigned f = t->op == TO_CALL ? EF_CALL : t->op == TO_STORE ? EF_STORE : 0, j;
    if (t->op == TO_LOAD && (nd(x->L, kid(x->L, n, 0))->op == TO_DEREF || nd(x->L, kid(x->L, n, 0))->op == TO_FIELD))
        f |= EF_MEM;
    for (j = 0; j < t->nkids; j++)
        f |= effects(x, kid(x->L, n, j));
    return f;
}

/* C leaves the order of a node's operands open.  A node whose operands include a call and, in another operand, a call, a store or a
 * load through a pointer would read memory in an order the evaluator picked: refused.  (A scalar local read beside a call is fine:
 * no call reaches a slot; every read of a local object is a field or element load, which counts as a load through a pointer.)  One
 * effectful operand alone is allowed. */
void unseq(Ctx *x, uint32_t n)
{
    const TNode *t = nd(x->L, n);
    unsigned calls = 0, any = 0, j;
    for (j = 0; j < t->nkids; j++) {
        unsigned f = effects(x, kid(x->L, n, j));
        calls += (f & EF_CALL) != 0;
        any += f != 0;
    }
    if (calls && any > 1)
        unsup(x, "operands of one operation with a call in one and a call, store or load through a pointer in another");
}

/* unseq for a node whose operands are unsequenced: the operands of a call, an arithmetic or comparison operator, a pointer addition, a store. */
void unseq_node(Ctx *x, uint32_t n)
{
    const TNode *t = nd(x->L, n);
    if (t->nkids > 1 && (t->op == TO_CALL || t->op == TO_BINOP || t->op == TO_CMP || t->op == TO_PTRADD || t->op == TO_STORE))
        unseq(x, n);
}

/* Is the spec tree at n of pool k argument-only: parameters read by value, constants and $len of a parameter, no result, field, dereference or other memory? *named is set when it reads a parameter. */
static bool arg_only(const Contract *k, uint32_t n, bool *named)
{
    const TNode *t;
    uint32_t j;
    size_t i;
    if (n == TN)
        return true;
    t = &k->e->nodes.data[n];
    switch (t->op) {
    case TO_SYM:
        for (i = 0; i < k->psym.len; i++)
            if (t->sym != SYM_NONE && k->psym.data[i] == t->sym) {
                *named = true;
                return true;
            }
        return false;
    case TO_CONST: case TO_LOAD: case TO_CAST: case TO_UNOP: case TO_BINOP: case TO_CMP:
    case TO_LOGAND: case TO_LOGOR: case TO_PTRADD: case TO_LEN: case TO_SPEC:
        break;
    default:
        return false;
    }
    for (j = 0; j < t->nkids; j++)
        if (!arg_only(k, k->e->kids.data[t->kid0 + j], named))
            return false;
    return true;
}

/* The canonical record type ty names, or 0; an array type names its element's (a decayed array field points at its elements). */
static TypeId rec_of(Ctx *x, TypeId ty)
{
    if (tkind(x->c, ty) == TY_ARRAY)
        ty = type_base(&x->c->tt, type_canon(&x->c->tt, ty));
    return type_is_record(&x->c->tt, ty) ? type_record(&x->c->tt, ty)->ty : 0;
}

/* Is call argument arg, after pointer casts, the address of a field (`&p->m`, `&p[i].m`, a decayed array field)?  fld is that field. */
static bool opaque_arg(Ctx *x, uint32_t arg, uint32_t *fld)
{
    while (nd(x->L, arg)->op == TO_CAST && is_ptr(x->c, nd(x->L, arg)->ty) && is_ptr(x->c, nd(x->L, kid(x->L, arg, 0))->ty))
        arg = kid(x->L, arg, 0);
    if (nd(x->L, arg)->op != TO_ADDR || nd(x->L, kid(x->L, arg, 0))->op != TO_FIELD)
        return false;
    *fld = kid(x->L, arg, 0);
    return true;
}

/* An ensures conjunct over the arguments alone that they violate makes the path after the call vacuous (a later read proves silently), so it is owed like a requires; a top-level && is split so a conjunct beside a `return` one is still owed. */
static void ens_goals(Ctx *x, St *s, SrcLoc loc, const char *name, const Contract *k, uint32_t n, const Val *a)
{
    const TNode *t = &k->e->nodes.data[n];
    bool named = false;
    if (t->op == TO_SPEC || t->op == TO_LOGAND) {      /* a spec's expression is its one kid; && splits into its two */
        uint32_t j;
        for (j = 0; j < t->nkids; j++)
            ens_goals(x, s, loc, name, k, k->e->kids.data[t->kid0 + j], a);
    } else if (arg_only(k, n, &named) && named) {
        x->args = a;
        check(x, s, loc, fmt_a(x, "ensures of %s at its arguments", name), spec_expr_term(x, s, n, k));
    }
}

/* A call: its arguments, what it owes the callee's contract, then its havoc and result under that contract's ensures.  The callee's body is
 * never seen: a callee without a contract changes every field array and returns a fresh value. */
/* Whether a callee of this name can return a second time (setjmp after a longjmp, vfork in the child): the state at that return is
 * not the one after the first, and the path from the call does not model it.  The names are gcc's (special_function_p: a leading
 * `_`, `__` or `__x` dropped), since glibc marks none of them returns_twice; the attribute itself the front end does not record
 * (PARKED "returns_twice attribute"). */
static bool returns_twice(const char *name)
{
    static const char *const tw[] = {"setjmp", "sigsetjmp", "savectx", "vfork", "getcontext", "setjmp_syscall", "qsetjmp"};
    size_t i;
    if (name[0] == '_')
        name += name[1] == '_' ? 2 + (name[2] == 'x') : 1;
    for (i = 0; i < sizeof tw / sizeof *tw; i++)
        if (!strcmp(name, tw[i]))
            return true;
    return false;
}

static Val ev_call(Ctx *x, St *s, uint32_t n)
{
    const TNode *t = nd(x->L, n);
    const Contract *k;
    uint32_t na = t->nkids, j;
    Val *a, *bp, r;
    TypeId *orec;
    bool vd, usable, sg = false, opaque = false;
    int ral;
    unsigned w = 0;
    size_t i;
    char nm[24];
    const char *name;
    if (x->inspec)
        return unsup(x, "a call in a spec");
    if (t->pun)
        return unsup(x, "an indirect call");
    if (t->width)
        return unsup(x, "a call of a function without a prototype or with a variable argument list");
    vd = tkind(x->c, t->ty) == TY_VOID;
    ral = is_ptr(x->c, t->ty) ? node_alloc(x, PAR_LOCAL, n) : -1;      /* a pointer result is the allocation scan_nodes made for this call node */
    if (!vd && is_ptr(x->c, t->ty) && ral < 0)
        return unsup(x, "a call with a pointer result");
    if (!vd && ral < 0 && !int_ty(x, t->ty, &w, &sg))
        return unsup(x, "a call with a result outside the subset");
    name = cident(x->c, csym(x->c, t->sym)->name);
    if (returns_twice(name))
        return unsup(x, "a call of a function that returns twice (%s)", name);
    a = xa(x, (na ? na : 1) * sizeof *a);
    bp = xa(x, (na ? na : 1) * sizeof *bp);
    orec = xa(x, (na ? na : 1) * sizeof *orec);
    for (j = 0; j < na; j++) {
        uint32_t fld, d, off;
        if (opaque_arg(x, kid(x->L, n, j), &fld)) {       /* an interior address: only its base pointer is a value (b1 below) */
            if (is_ptr(x->c, nd(x->L, fld)->ty))
                return unsup(x, "the address of a pointer field");
            bp[j] = field_base(x, s, fld, &d, &off);
            orec[j] = rec_of(x, nd(x->L, fld)->ty);
            a[j] = mkv(V_VOID, 0, 0, false);
            opaque = true;
            continue;
        }
        a[j] = ev(x, s, kid(x->L, n, j));
        if (a[j].k != V_PTR)
            a[j] = bv(x, a[j]);
        bp[j] = a[j];
        orec[j] = a[j].k == V_PTR ? x->al.data[a[j].al].rec : 0;
    }
    k = sum_find(x->c, t->sym);
    if (k && (k->unlowerable || k->call_unusable))
        return unsup(x, "a call of a function whose contract does not lower");
    usable = k && (k->req.len || k->ens.len);
    if (usable && opaque)
        return unsup(x, "an interior address given to a callee with a contract");
    x->assume |= 4 | 16;
    if (!k)
        x->assume |= 32;
    if (usable) {
        x->assume |= 8;
        if (k->psym.len != na)
            return unsup(x, "a call whose arguments do not match the contract's parameters");
        for (j = 0; j < na; j++) {
            if (a[j].k != V_PTR)
                continue;
            for (i = 0; i < j; i++)
                if (a[i].k == V_PTR && a[i].al == a[j].al)
                    return unsup(x, "aliased pointer arguments");
            for (i = 0; i < na; i++)
                if (i != j && a[i].k == V_PTR && path_under(x, a[j].al, a[i].al))
                    return unsup(x, "a pointer argument beside a pointer field of it");
            if (!ptr_compatible(x, a[j].al, pointee(x->c, nd(x->L, kid(x->L, n, j))->ty), NULL))
                return unsup(x, "an argument of another element type");
        }
    }
    for (j = 0; j < na; j++) {                  /* b1: a struct-pointer parameter points to at least one element; the callee's own proof assumes it */
        if (bp[j].k == V_PTR) {             /* a struct (or array) pointee must be the object's own: the callee assumes one such element (a pointee array: its whole length) */
            TypeId pt = pointee(x->c, nd(x->L, kid(x->L, n, j))->ty);
            if (tkind(x->c, pt) == TY_ARRAY || (rec_of(x, pt) != 0 && rec_of(x, pt) != orec[j]))
                return unsup(x, "an argument of another struct type");
        }
        if (bp[j].k == V_BV && is_ptr(x->c, nd(x->L, kid(x->L, n, j))->ty)) {      /* a NULL: the callee assumes one element of a struct or array pointee */
            TypeId pt = pointee(x->c, nd(x->L, kid(x->L, n, j))->ty);
            if (tkind(x->c, pt) == TY_ARRAY || rec_of(x, pt) != 0)
                return unsup(x, "a NULL given to a struct pointer");
        }
        if (bp[j].k == V_PTR && x->al.data[bp[j].al].rec && !in_object(x, bp[j]))
            check(x, s, t->loc, fmt_a(x, "valid pointer for %s", name), op2(x, PS_BVULT, bp[j].t, x->al.data[bp[j].al].len));
    }
    if (usable)
        for (i = 0; i < k->req.len; i++) {
            x->args = a;
            check(x, s, t->loc, fmt_a(x, "requires of %s", name), spec_term(x, s, k->req.data[i], k));
        }
    if (usable)
        for (i = 0; i < k->ens.len; i++)
            ens_goals(x, s, t->loc, name, k, k->ens.data[i], a);
    for (i = 0; i < x->fa.len; i++) {           /* the callee may store to anything it can reach: every field array is fresh */
        snprintf(nm, sizeof nm, "H%zu_%u", i, x->nfresh++);
        s->mem[i] = ps_var(&x->ps, nm, PS_ARR, x->fa.data[i].w);
    }
    if (vd) {
        r = mkv(V_VOID, 0, 0, false);
    } else if (ral >= 0) {
        r = mkv(V_PTR, zero64(x), 64, false);
        r.al = ral;
    } else {
        snprintf(nm, sizeof nm, "c%u", x->nfresh++);
        r = mkv(V_BV, ps_var(&x->ps, nm, PS_BV, w), w, sg);
        if (tkind(x->c, t->ty) == TY_BOOL)
            push_hy(s, op2(x, PS_BVULT, r.t, ps_bvc(&x->ps, w, 2)));
    }
    if (usable) {
        Val save = x->ret;
        x->ret = r;
        for (i = 0; i < k->ens.len; i++) {
            x->args = a;
            push_hy(s, spec_term(x, s, k->ens.data[i], k));
        }
        x->ret = save;
    }
    if (csym(x->c, t->sym)->flags & CSF_NORETURN)      /* the path ends here */
        push_hy(s, notq(x, ps_true(&x->ps)));
    return r;
}

Val ev(Ctx *x, St *s, uint32_t n)
{
    Cfg *L = x->L;
    const TNode *t = nd(L, n);
    unsigned w;
    bool sg;
    if (x->hascall && !x->inspec)
        unseq_node(x, n);
    switch (t->op) {
    case TO_CALL: return ev_call(x, s, n);
    case TO_CONST:
        if (is_ptr(x->c, t->ty) && t->val == 0)         /* NULL: a 64-bit zero of pointer type */
            return mkv(V_BV, ps_bvc(&x->ps, 64, 0), 64, false);
        if (!int_ty(x, t->ty, &w, &sg))
            return unsup(x, "a constant of a non-integer type");
        return mkv(V_BV, ps_bvc(&x->ps, w, w == 64 ? (uint64_t)t->val : (uint64_t)t->val & ((1ull << w) - 1)), w, sg);
    case TO_LOAD: return ev_load(x, s, n);
    case TO_ADDR: {                             /* the address of a local object: its allocation at offset 0; `&*e` is e (taking an address reads nothing) */
        int a = obj_base(x, n);
        Val p;
        if (a < 0 && nd(L, kid(L, n, 0))->op == TO_DEREF) {
            p = ev(x, s, kid(L, kid(L, n, 0), 0));
            if (is_ptr(x->c, nd(L, kid(L, n, 0))->ty))
                return unsup(x, "the address of a pointer element");
            return p.k == V_PTR ? p : unsup(x, "the %s operation", opn[t->op]);
        }
        if (a < 0 && nd(L, kid(L, n, 0))->op == TO_FIELD && tkind(x->c, nd(L, kid(L, n, 0))->ty) == TY_ARRAY) {      /* a decayed array member: its child allocation */
            uint32_t d, off;
            const char *why;
            int ch;
            Val r;
            if (!field_chain(x, kid(L, n, 0), &d, &off, &why))
                return unsup(x, "%s", why);
            p = chain_base(x, s, d);
            if (p.k != V_PTR)
                return unsup(x, "a dereference of a non-pointer");
            if (!is_const0(x, p.t))
                return unsup(x, "an array member of an indexed element");
            ch = path_find(x, p.al, off);
            if (ch < 0)
                return unsup(x, "the addr operation (no member allocation)");
            if (!param_rec(x, p.al) && !in_object(x, p)) {
                if (x->inspec)
                    return unsup(x, "an array member of a pointer field in a spec");
                check(x, s, nd(L, n)->loc, fmt_a(x, "valid pointer for %s", x->al.data[p.al].name), op2(x, PS_BVULT, p.t, x->al.data[p.al].len));
            }
            r = mkv(V_PTR, zero64(x), 64, false);
            r.al = ch;
            return r;
        }
        if (a < 0)
            return unsup(x, "the %s operation", opn[t->op]);
        p = mkv(V_PTR, zero64(x), 64, false);
        p.al = a;
        return p;
    }
    case TO_STORE: return ev_store(x, s, n);
    case TO_POST: {
        const TNode *st = nd(L, kid(L, n, 0)), *lv;
        int i;
        if (st->op != TO_STORE || (lv = nd(L, kid_at(L, kid(L, n, 0), 0)))->op != TO_SYM || (i = slot_of(x, lv->sym, false)) < 0) {
            int pi;
            if (st->op == TO_STORE && lv->op == TO_SYM && (pi = pslot_of(x, lv->sym, false)) >= 0) {      /* a pointer entry: the old value, then the store */
                Val old = ptr_entry(x, s, pi);
                ev(x, s, kid(L, n, 0));
                return old;
            }
            return unsup(x, "a post-increment of something but a local");
        }
        {
            Val old = mkv(V_BV, s->loc[i], x->sl.data[i].w, x->sl.data[i].sgn);
            ev(x, s, kid(L, n, 0));
            return old;
        }
    }
    case TO_CAST: {
        Val a;
        if (tkind(x->c, t->ty) == TY_VOID) {     /* (void)e: e's effects, no value (a void ?: lowers to branches and leaves no node) */
            if (kid(L, n, 0) != TN)
                ev(x, s, kid(L, n, 0));
            return mkv(V_VOID, 0, 0, false);
        }
        a = ev(x, s, kid(L, n, 0));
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
        if (a.k == V_PTR && b.k == V_PTR && (t->pun == P_EQEQ || t->pun == P_NE)) {
            PsT e;
            if (a.al == b.al)
                e = op2(x, PS_EQ, a.t, b.t);
            else {
                char nm[48];
                snprintf(nm, sizeof nm, "peq%u", x->nfresh++);
                e = ps_var(&x->ps, nm, PS_BOOL, 0);
            }
            return boolv(x, t->ty, t->pun == P_EQEQ ? e : notq(x, e));
        }
        if (a.k == V_PTR || b.k == V_PTR) {         /* only == and != against NULL (the one 64-bit zero of pointer type): the pointer's own test */
            Val p = a.k == V_PTR ? a : b, o = a.k == V_PTR ? b : a;
            if ((t->pun != P_EQEQ && t->pun != P_NE) || o.k != V_BV || !is_const0(x, o.t))
                return unsup(x, "a pointer comparison");
            return boolv(x, t->ty, t->pun == P_EQEQ ? notq(x, cnd(x, p)) : cnd(x, p));
        }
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
        if ((uint64_t)t->val != x->al.data[p.al].elem_bytes)
            return unsup(x, "pointer arithmetic with another element size");
        p.t = op2(x, PS_BVADD, p.t, ext64(x, i));
        return p;
    }
    case TO_RESULT:
        if (x->ret.k == V_PTR)
            return unsup(x, "return of a pointer in an ensures");
        if (!x->ret.t)             /* falling off the end of a non-void function: no value (C11 6.9.1p12) */
            return unsup(x, "an ensures naming return on a path that returns no value");
        return x->ret;
    case TO_LEN: {
        Val p = ev(x, s, kid(L, n, 0));
        if (p.k != V_PTR)
            return unsup(x, "$len of something but a pointer parameter");
        {   /* what remains past the pointer's offset: len - off, or 0 at, past or before (a negative offset) the end */
            PsT len = x->al.data[p.al].len, z = ps_bvc(&x->ps, 64, 0);
            if (is_const0(x, p.t))
                return mkv(V_BV, len, 64, false);
            return mkv(V_BV, ps_ite(&x->ps, andq(x, op2(x, PS_BVSLE, z, p.t), op2(x, PS_BVULE, p.t, len)), op2(x, PS_BVSUB, len, p.t), z), 64, false);
        }
    }
    case TO_SLICEEQ: return ev_slice(x, s, n);
    default: return unsup(x, "the %s operation", opn[t->op]);
    }
}
