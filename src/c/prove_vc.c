/* prove_vc.c - the evaluator of --prove: one TNode of a function's Cfg to a solver term, with the goals its operation
 * owes (docs/PROVE_OBLIGATIONS_DESIGN.md). */
#include "c/prove_int.h"

/* ---- expressions ---- */


PsT cnd(Ctx *x, const St *s, Val v)
{
    if (v.k == V_BOOL)
        return v.t;
    if (v.k == V_VOID)
        unsup(x, "the value of a void or record-typed call");
    if (v.k == V_PTR)
        return notq(x, ptr_isnull(x, s, v));
    if (v.k == V_INT)
        return notq(x, op2(x, PS_EQ, v.t, ps_intc(&x->ps, 0)));
    return notq(x, op2(x, PS_EQ, v.t, ps_bvc(&x->ps, v.w, 0)));
}

Val bv(Ctx *x, Val v)
{
    if (v.k == V_VOID)
        return unsup(x, "the value of a void or record-typed call");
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

PsT zero64(Ctx *x) { return ps_bvc(&x->ps, 64, 0); }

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
 * something goes through here, and none runs in a spec (a spec's value has no path to owe on).  g is owed only where no waiting
 * noreturn call sequenced before the node ends the path (seq_dead), and only that much is assumed: a dying path must not hand g to
 * a sibling that may run before the kill.  opord: g orders the operands' accesses, so a kill under the node excuses nothing. */
void check_at(Ctx *x, St *s, SrcLoc loc, const char *label, PsT g, bool opord)
{
    PsT d;
    if (x->inspec)
        unsup(x, "an operation that owes a proof, in a spec");
    if ((d = seq_dead(x, s, x->gnode, opord)))
        g = op2(x, PS_OR, g, d);
    add_goal(x, s, loc, label, g);
    push_hy(s, g);
}

void check(Ctx *x, St *s, SrcLoc loc, const char *label, PsT g)
{
    check_at(x, s, loc, label, g, false);
}

/* Is p a constant offset inside a local object?  It owes no bounds goal (the term DAG does not fold, so the solver would be asked). */
bool in_object(Ctx *x, Val p)
{
    int64_t lo, hi;
    uint64_t n = x->al.data[bnd(x, p.al)].nelem;
    return n && ps_range(&x->ps, p.t, &lo, &hi) && lo == hi && lo >= 0 && (uint64_t)lo < n;
}

/* Is p known to name an element, owing no bounds goal: a constant offset inside a local object, or element 0 of a struct-pointer parameter (a
 * member window is indexed by its parent's element, so the parent decides)? */
bool known_elem(Ctx *x, Val p)
{
    return in_object(x, p) || (is_const0(x, p.t) && param_rec(x, bnd(x, p.al)));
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
    const Alloc *a = &x->al.data[bnd(x, p.al)];
    if (known_elem(x, p))
        return;
    check(x, s, loc, fmt_a(x, write ? "bounds write %s" : "bounds read %s", a->name), op2(x, PS_BVULT, p.t, alen(x, s, p.al)));
}

static Val ev_slice(Ctx *x, St *s, uint32_t n)
{
    Val v[6];
    PsT lo, hi, lo2, hi2, a, b, d, k, bound, eq;
    const FArr *FA, *FB;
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
    if (x->al.data[v[0].al].win == WIN_MEM || x->al.data[v[3].al].win == WIN_MEM)
        return unsup(x, "a slice of the address of a member");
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
    bound = andq(x, bound, op2(x, PS_BVULE, hi, alen(x, s, v[0].al)));
    bound = andq(x, bound, op2(x, PS_BVULE, lo2, hi2));
    bound = andq(x, bound, op2(x, PS_BVULE, hi2, alen(x, s, v[3].al)));
    bound = andq(x, bound, op2(x, PS_EQ, d, op2(x, PS_BVSUB, hi2, lo2)));
    k = ps_fresh(&x->ps, PS_BV, 64);
    v[0].t = op2(x, PS_BVADD, lo, k);       /* the element the forall's k names, in each slice */
    v[3].t = op2(x, PS_BVADD, lo2, k);
    a = mem_sel(x, s->mem[farr_of(x, v[0].al, 0)], aaddr(x, s, v[0], 0));
    b = mem_sel(x, s->mem[farr_of(x, v[3].al, 0)], aaddr(x, s, v[3], 0));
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
 * allocation whose element type is d's.  The front half of a field access. */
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
static Val field_access(Ctx *x, St *s, uint32_t fld, int *f, uint32_t *offp, bool write)
{
    uint32_t d, off;
    Val p = field_base(x, s, fld, &d, &off);
    if (type_is_record(&x->c->tt, nd(x->L, fld)->ty) || tkind(x->c, nd(x->L, fld)->ty) == TY_ARRAY)
        return unsup(x, "a struct copy");         /* it would move the pointers inside */
    *f = farr_of(x, p.al, off);
    *offp = off;
    access(x, s, p, nd(x->L, d)->loc, write);
    return p;
}

/* A load at node n of the pointer cell at byte offset off of allocation al (W4): a cell the function stores to refuses when a sibling
 * may write it (seq_pois would hand back another term).  A stale cell (a call may have re-pointed it) gives each of its path objects a
 * new object when cell_remakable says nothing else names them, else refuses; stale itself is tested here, never through seq_pois.  Either
 * way the read is logged, so a sibling store to the cell is unsequenced against it.  A cell with no slot is stored by nothing the walk
 * runs.  lo: the access log's length before the load's operand. */
static void cell_read(Ctx *x, St *s, uint32_t n, int al, uint32_t off, uint32_t lo)
{
    int c = cell_find(x, al, off);
    uint32_t hi = ACCN(x);
    size_t i;
    if (c < 0)
        return;
    seq_check(x, s, nd(x->L, n)->loc, &lo, &hi, 1, logacc(x, s, c, (Addr){0, 0}, false));
    if (s->loc[c]) {
        if (seq_pois(x, n, c, s->loc[c]) != s->loc[c])
            unsup(x, "a pointer read after the function may have re-pointed it");
        return;
    }
    if (!cell_remakable(x, c) || seq_pois(x, n, c, 1) != 1)        /* a sibling may store it (an initialiser's elements): as above */
        unsup(x, "a pointer read after the function may have re-pointed it");
    for (i = 0; i < x->al.len; i++)
        if (path_cell(x, (int)i) == c)
            obj_remake(x, s, (int)i, ps_fresh(&x->ps, PS_BV, 64));
    s->loc[c] = ps_fresh(&x->ps, PS_BV, 64);
}

/* The load ld of a pointer field: a static pointer to the path allocation of the field of the struct its parent pointer addresses
 * (it reads no state).  Only the first element of the parent's allocation has one: `s[1].d` and `(c+1)->p` refuse. */
static Val path_load(Ctx *x, St *s, uint32_t ld)
{
    uint32_t fld = kid(x->L, ld, 0), d, off, lo = ACCN(x);
    const char *why;
    Val p, r;
    int a;
    if (x->args && x->atens)        /* a requires is a goal over the caller's own path; an ensures would assume its function-wide length (PARKED) */
        return unsup(x, "a pointer field named by a callee's ensures");
    if (!field_chain(x, fld, &d, &off, &why))
        return unsup(x, "%s", why);
    p = chain_base(x, s, d);
    if (p.k != V_PTR)
        return unsup(x, "a dereference of a non-pointer");
    if (!is_const0(x, p.t))
        return unsup(x, "a pointer field of an indexed element");
    if (x->al.data[p.al].rec != (type_is_record(&x->c->tt, nd(x->L, d)->ty) ? type_record(&x->c->tt, nd(x->L, d)->ty)->ty : 0))
        return unsup(x, "a pointer field through a pointer of another struct type");
    a = path_at(x, p.al, off);
    if (a < 0)
        return unsup(x, "a pointer field that is not one of the pointer's allocations");
    cell_read(x, s, ld, p.al, off, lo);
    if (!known_elem(x, p)) {      /* the parent is itself a path: its first element is not assumed to exist */
        if (x->inspec)
            return unsup(x, "a pointer field of a pointer field in a spec");
        check(x, s, nd(x->L, ld)->loc, fmt_a(x, "valid pointer for %s", x->al.data[bnd(x, p.al)].name), op2(x, PS_BVULT, p.t, alen(x, s, p.al)));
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
        seq_replay(x, s, (uint32_t)t->val);     /* the accesses of the roots that fill it are this operand's (prove_seq.c) */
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
        if (i >= 0) {
            logacc(x, s, i, (Addr){0, 0}, false);
            return mkv(V_BV, seq_pois(x, n, i, s->loc[i]), x->sl.data[i].w, x->sl.data[i].sgn);
        }
        if ((a = pslot_of(x, t->sym, false)) >= 0) {
            Val p = ptr_entry(x, s, a);
            logacc(x, s, a, (Addr){0, 0}, false);
            p.t = seq_pois(x, n, a, p.t);       /* a poisoned entry: a fresh offset in the same allocation */
            return p;
        }
        a = alloc_of_sym(x, t->sym);
        if (a >= 0 && !is_ptr(x->c, nd(x->L, n)->ty))
            return unsup(x, "a struct or array by value");
        if (a >= 0) {
            Val p = mkv(V_PTR, zero64(x), 64, false);
            p.al = a;
            return p;
        }
    } else if (t->op == TO_DEREF) {
        uint32_t lo = ACCN(x), hi;
        Val p = ev(x, s, kid(x->L, lv, 0));
        const FArr *a;
        const char *why;
        int f, ea;
        bool sg;
        Addr ad;
        hi = ACCN(x);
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
            cell_read(x, s, n, p.al, 0, lo);
            r.al = ea;
            return r;
        }
        f = farr_of(x, p.al, 0);
        a = &x->fa.data[f];
        sg = a->sgn;
        if (nd(x->L, n)->ty && !ptr_compatible(x, p.al, nd(x->L, n)->ty, &sg))
            return unsup(x, "an access of another element type");
        access(x, s, p, nd(x->L, lv)->loc, false);
        ad = aaddr(x, s, p, 0);
        seq_check(x, s, nd(x->L, lv)->loc, &lo, &hi, 1, logacc(x, s, (int)x->sl.len + f, ad, false));
        return mkv(V_BV, mem_sel(x, seq_pois(x, n, (int)x->sl.len + f, s->mem[f]), ad), a->w, sg);
    } else if (t->op == TO_FIELD) {
        int f;
        uint32_t lo = ACCN(x), hi, foff;
        unsigned fw;
        bool fsg;
        Addr ad;
        Val p;
        if (is_ptr(x->c, nd(x->L, n)->ty))
            return path_load(x, s, n);
        p = field_access(x, s, lv, &f, &foff, false);
        hi = ACCN(x);
        int_ty(x, nd(x->L, lv)->ty, &fw, &fsg);     /* the field's own sign: its array may be the class's, made for another field */
        ad = aaddr(x, s, p, foff);
        seq_check(x, s, nd(x->L, lv)->loc, &lo, &hi, 1, logacc(x, s, (int)x->sl.len + f, ad, false));
        return mkv(V_BV, mem_sel(x, seq_pois(x, n, (int)x->sl.len + f, s->mem[f]), ad), fw, fsg);
    }
    return unsup(x, "a load of a %s", opn[t->op]);
}

/* The pointer a store to memory writes through: the target lv (a dereference or a field access) evaluated on s; d is the dereference the
 * field chain ends at (lv itself for a dereference) and off its byte offset.  Shared with the loop frame (prove_frame.c), which asks for
 * the address a store writes without running it. */
Val store_ptr(Ctx *x, St *s, uint32_t lv, uint32_t *d, uint32_t *off)
{
    Val p;
    *d = lv;
    *off = 0;
    if (nd(x->L, lv)->op == TO_DEREF) {
        const char *why;
        p = ev(x, s, kid(x->L, lv, 0));
        if ((why = qual_why(x, nd(x->L, lv)->ty, false)))
            return unsup(x, "%s", why);
        if (p.k != V_PTR)
            return unsup(x, "a store through a non-pointer");
        if (x->al.data[p.al].rec)
            return unsup(x, "a store through a view of a struct allocation");
        return p;
    }
    return field_base(x, s, lv, d, off);
}

static Val ev_store(Ctx *x, St *s, uint32_t n)
{
    uint32_t lv = kid(x->L, n, 0);
    const TNode *t = nd(x->L, lv);
    SrcLoc loc = nd(x->L, n)->loc;
    uint32_t lo[2], hi[2];          /* the operands' accesses: the value's, then the target address's (6.5.16p3: unsequenced) */
    Val v, p;
    Addr ad;
    uint32_t d = lv, off = 0;
    bool cell, dead = t->op != TO_REG && seq_unseen(x, n);      /* a noreturn call runs first: the goals are owed, the state stays (a register is the lowering's, and is always written) */
    int pi, k = -1;
    lo[0] = ACCN(x);
    v = ev(x, s, kid(x->L, n, 1));
    hi[0] = lo[1] = hi[1] = ACCN(x);
    if (x->inspec)
        return unsup(x, "an assignment in a spec");
    if ((t->op == TO_REG || t->op == TO_SYM) && (pi = pslot_of(x, t->op == TO_REG ? (uint32_t)t->val : t->sym, t->op == TO_REG)) >= 0) {      /* a pointer entry: the value must be a pointer into its allocation */
        if (v.k != V_PTR)
            return unsup(x, "a pointer assigned a non-pointer (NULL or an integer)");
        if (v.al != x->sl.data[pi].al)
            return unsup(x, "a pointer that is assigned two allocations");
        if (!dead)
            s->loc[pi] = v.t;
        if (t->op == TO_SYM) {          /* a lowering register is not logged */
            seq_check(x, s, loc, lo, hi, 2, logacc(x, s, pi, (Addr){0, 0}, true));
            if (!dead)
                s->loc[pi] = seq_pois(x, n, pi, v.t);       /* a sibling may store after it (prove_pois.c) */
        }
        return v;
    }
    cell = (t->op == TO_DEREF || t->op == TO_FIELD) && is_ptr(x->c, t->ty);
    if (!cell)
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
        if (i < 0)
            return unsup(x, "an assignment to a parameter or a pointer");
        if (v.w != x->sl.data[i].w)
            return unsup(x, "a store of another width");
        seq_check(x, s, loc, lo, hi, 2, logacc(x, s, i, (Addr){0, 0}, true));
        if (!dead)
            s->loc[i] = seq_pois(x, n, i, v.t);
        return v;
    }
    if (t->op != TO_DEREF && t->op != TO_FIELD)
        return unsup(x, "a store to a %s", opn[t->op]);
    /* A store to memory: one address for both kinds of target (the pointer p and the member's byte offset in its element), then an
     * integer array takes the value, or a pointer cell (W3) drops it and goes stale, unless the store is fresh. */
    p = store_ptr(x, s, lv, &d, &off);
    if (cell) {
        if (t->op == TO_FIELD && x->al.data[p.al].rec != (type_is_record(&x->c->tt, nd(x->L, d)->ty) ? type_record(&x->c->tt, nd(x->L, d)->ty)->ty : 0))
            return unsup(x, "a pointer field through a pointer of another struct type");
    } else {
        if (t->op == TO_FIELD && (type_is_record(&x->c->tt, t->ty) || tkind(x->c, t->ty) == TY_ARRAY))
            return unsup(x, "a struct copy");         /* it would move the pointers inside */
        k = (int)x->sl.len + farr_of(x, p.al, off);
        if (v.w != x->fa.data[k - (int)x->sl.len].w || (t->op == TO_DEREF && t->ty && !ptr_compatible(x, p.al, t->ty, NULL)))
            return unsup(x, "a store of another element width");
    }
    access(x, s, p, nd(x->L, d)->loc, true);
    hi[1] = ACCN(x);
    if (cell) {
        k = cell_find(x, p.al, off);
        if (k < 0 || k != store_cell(x, lv))        /* the scan's holder is a hint, the evaluated one the authority; the region rule reads the scan's */
            return unsup(x, "a pointer stored where the function has no pointer cell");
        seq_check(x, s, loc, lo, hi, 2, logacc(x, s, k, (Addr){0, 0}, true));
        if ((pi = fresh_store(x, n)) >= 0) {        /* a fresh store (docs/PROVE_READBACK_PLAN.md, F3): the cell keeps its path allocation with a new length; its contents the value's call has made fresh */
            if (!is_const0(x, p.t))                 /* fresh_store's (c) names element 0; anything else would be a store this model cannot place */
                return unsup(x, "a call result stored into a field of an indexed element");
            /* the new object's length is the call result's where the two count in one element size (docs/PROVE_STORED_LEN_PLAN.md, S3), else unknown */
            if (!dead) {
                obj_remake(x, s, pi, v.k == V_PTR && x->al.data[v.al].elem_bytes == x->al.data[pi].elem_bytes ? alen(x, s, v.al) : ps_fresh(&x->ps, PS_BV, 64));
                s->loc[k] = ps_fresh(&x->ps, PS_BV, 64);
            }
            v = mkv(V_PTR, zero64(x), 64, false);       /* the store's value is the field's allocation, so the refusals for an argument beside a field of it see it */
            v.al = pi;
            return v;
        }
        if (!dead)
            s->loc[k] = 0;
        return v;
    }
    ad = aaddr(x, s, p, off);
    seq_check(x, s, loc, lo, hi, 2, logacc(x, s, k, ad, true));
    if (!dead)
        s->mem[k - (int)x->sl.len] = seq_pois(x, n, k, mem_put(x, s->mem[k - (int)x->sl.len], ad, v.t));
    return v;
}

/* ---- calls (T7) ---- */

/* What evaluating the subtree of n may do to memory or read from it: a call, a store (a post-increment holds one), a load through a
 * pointer.  Read from the table scan_syms fills, so a chain of n operations costs n, not n squared. */
unsigned effects(Ctx *x, uint32_t n)
{
    return x->eff[n] & (EF_CALL | EF_STORE | EF_MEM);
}

/* n's two operands, unsequenced: their values, and the goals their accesses owe (prove_seq.c). */
static void ev2(Ctx *x, St *s, uint32_t n, Val *a, Val *b)
{
    uint32_t lo[2], hi[2];
    lo[0] = ACCN(x);
    *a = ev(x, s, kid(x->L, n, 0));
    hi[0] = lo[1] = ACCN(x);
    *b = ev(x, s, kid(x->L, n, 1));
    hi[1] = ACCN(x);
    seq_check(x, s, nd(x->L, n)->loc, lo, hi, 2, -1);
}

static Val ev1(Ctx *x, St *s, uint32_t n);

/* n's value on s; while it runs, n is the node whose goals check() owes (a refusal leaves gnode for prove_run's guard to reset). */
Val ev(Ctx *x, St *s, uint32_t n)
{
    uint32_t save = x->gnode;
    Val v;
    x->gnode = n;
    v = ev1(x, s, n);
    x->gnode = save;
    return v;
}

static Val ev1(Ctx *x, St *s, uint32_t n)
{
    Cfg *L = x->L;
    const TNode *t = nd(L, n);
    unsigned w;
    bool sg;
    switch (t->op) {
    case TO_CALL: return prove_call(x, s, n);
    case TO_COMMA:                  /* sequenced: the left operand's goals, calls and stores, then the right's value (a comma with control flow is lowered by tcfg) */
        ev(x, s, kid(L, n, 0));
        return ev(x, s, kid(L, n, 1));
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
        if (a < 0 && nd(L, kid(L, n, 0))->op == TO_FIELD) {      /* a decayed array member: its array window (a value only at another element); else the window over the member's bytes (any type but a pointer) */
            uint32_t d, off;
            const char *why;
            TypeId mty = type_canon(&x->c->tt, nd(L, kid(L, n, 0))->ty);
            int ch;
            Val r;
            if (is_ptr(x->c, mty))
                return unsup(x, "the address of a pointer field");
            if (!field_chain(x, kid(L, n, 0), &d, &off, &why))
                return unsup(x, "%s", why);
            p = chain_base(x, s, d);
            if (p.k != V_PTR)
                return unsup(x, "a dereference of a non-pointer");
            if (!ptr_compatible(x, p.al, nd(L, d)->ty, NULL))
                return unsup(x, "an access of another element type");
            ch = tkind(x->c, mty) == TY_ARRAY ? win_find(x, p.al, off, mty, true) : -1;
            if (ch >= 0 && !is_const0(x, p.t))      /* the array window is element 0's: at another element the address is a value only */
                ch = -2;
            if (ch < 0) {
                int wi = win_find(x, p.al, off, mty, false);
                if (wi < 0)
                    return unsup(x, ch == -2 ? "an array member of an indexed element" : "the addr operation (no member allocation)");
                ch = wi;
            }
            if (!known_elem(x, p)) {          /* the address of an element's member: the element is owed where it is formed (a window carries the parent's index) */
                if (x->inspec)
                    return unsup(x, "an array member of a pointer field in a spec");
                check(x, s, nd(L, n)->loc, fmt_a(x, "valid pointer for %s", x->al.data[bnd(x, p.al)].name), op2(x, PS_BVULT, p.t, alen(x, s, p.al)));
            }
            r = mkv(V_PTR, x->al.data[ch].win == WIN_ARR ? zero64(x) : p.t, 64, false);      /* a member window carries its parent's element index, an array window its array index */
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
    case TO_POST: {                 /* the value before the store it wraps: the load the store's value starts from (tast.c incdec
                                     * builds it from the store's own target), then the store */
        uint32_t st = kid(L, n, 0), v = TN;
        Val old;
        if (nd(L, st)->op == TO_STORE) {
            for (v = kid(L, st, 1); nd(L, v)->op == TO_CAST; v = kid(L, v, 0)) {}
            if (nd(L, v)->nkids)
                for (v = kid(L, v, 0); nd(L, v)->op == TO_CAST; v = kid(L, v, 0)) {}
        }
        if (v == TN || nd(L, v)->op != TO_LOAD)
            return unsup(x, "a post-increment whose old value is not a load");
        old = ev(x, s, v);
        ev(x, s, st);
        return old;
    }
    case TO_CAST: {
        Val a;
        if (tkind(x->c, t->ty) == TY_VOID) {     /* (void)e: e's effects, no value (a void ?: lowers to branches and leaves no node, so no cast of one is placed) */
            ev(x, s, kid(L, n, 0));
            return mkv(V_VOID, 0, 0, false);
        }
        a = ev(x, s, kid(L, n, 0));
        if (tkind(x->c, t->ty) == TY_BOOL)
            return boolv(x, t->ty, cnd(x, s, a));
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
            return boolv(x, t->ty, notq(x, cnd(x, s, a)));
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
        ev2(x, s, n, &a, &b);
        return sh ? ev_shift(x, s, t, a, b) : dv ? ev_div(x, s, t, a, b) : ev_arith(x, t->pun, a, b, t->ty);
    }
    case TO_CMP: {
        Val a, b;
        ev2(x, s, n, &a, &b);
        if (a.k == V_PTR && b.k == V_PTR && (t->pun == P_EQEQ || t->pun == P_NE)) {
            PsT e;
            if (a.al == b.al)
                e = op2(x, PS_EQ, a.t, b.t);
            else
                e = ps_fresh(&x->ps, PS_BOOL, 0);
            return boolv(x, t->ty, t->pun == P_EQEQ ? e : notq(x, e));
        }
        if (a.k == V_PTR || b.k == V_PTR) {         /* only == and != against NULL (the one 64-bit zero of pointer type): the pointer's own test */
            Val p = a.k == V_PTR ? a : b, o = a.k == V_PTR ? b : a;
            if ((t->pun != P_EQEQ && t->pun != P_NE) || o.k != V_BV || !is_const0(x, o.t))
                return unsup(x, "a pointer comparison");
            return boolv(x, t->ty, t->pun == P_EQEQ ? notq(x, cnd(x, s, p)) : cnd(x, s, p));
        }
        a = ev_cmp(x, t->pun, a, b);
        return boolv(x, t->ty, a.t);
    }
    case TO_LOGAND: case TO_LOGOR: {            /* code's are lowered to branches (T8); only a spec's reach here, and a spec owes nothing */
        PsT a = cnd(x, s, ev(x, s, kid(L, n, 0))), b = cnd(x, s, ev(x, s, kid(L, n, 1)));
        return boolv(x, t->ty, op2(x, t->op == TO_LOGAND ? PS_AND : PS_OR, a, b));
    }
    case TO_PTRADD: {
        Val p, i;
        ev2(x, s, n, &p, &i);
        i = bv(x, i);
        if (p.k != V_PTR)
            return unsup(x, "pointer arithmetic on a non-parameter");
        if (x->al.data[p.al].win == WIN_MEM) {      /* q + 1 is not the next element's member: only a step known to be 0 stays, and that is q itself */
            int64_t lo, hi;
            if (!ps_range(&x->ps, i.t, &lo, &hi) || lo != 0 || hi != 0)
                return unsup(x, "pointer arithmetic on the address of a member");
            return p;
        }
        if ((uint64_t)t->val != x->al.data[p.al].elem_bytes)
            return unsup(x, "pointer arithmetic with another element size");
        p.t = op2(x, PS_BVADD, p.t, ext64(x, i));
        return p;
    }
    case TO_RESULT:
        if (!x->ret.t)             /* falling off the end of a non-void function: no value (C11 6.9.1p12) */
            return unsup(x, "an ensures naming return on a path that returns no value");
        return x->ret;
    case TO_LEN: {
        Val p = ev(x, s, kid(L, n, 0));
        if (p.k != V_PTR)
            return unsup(x, "$len of something but a pointer parameter");
        {   /* what remains past the pointer's offset: len - off, or 0 at, past or before (a negative offset) the end */
            PsT len = alen(x, s, p.al), z = ps_bvc(&x->ps, 64, 0), r, rem;
            TypeId pt = pointee(x->c, nd(L, kid(L, n, 0))->ty);
            uint64_t e = x->al.data[p.al].elem_bytes, sz;
            bool ok = true, one = x->al.data[p.al].win == WIN_MEM;
            if (one)        /* the one member object: its pointer's index is its parent's element, not an offset in it */
                len = ps_bvc(&x->ps, 64, 1);
            r = one || is_const0(x, p.t) ? len : ps_ite(&x->ps, andq(x, op2(x, PS_BVSLE, z, p.t), op2(x, PS_BVULE, p.t, len)), op2(x, PS_BVSUB, len, p.t), z);
            /* The count is in the operand's static pointee size (void: bytes; docs/PROVE_STORED_LEN_PLAN.md, S2).  Where that is not the
             * allocation's element size e, it is (elements * e + rem) / size: rem, the object's bytes past its last whole element, is an
             * unknown under e, fresh at each mention (a goal must hold for every rem, a hypothesis admits the real one; one term per
             * allocation would outlive the object a fresh store replaces). */
            sz = tkind(x->c, pt) == TY_VOID ? 1 : (uint64_t)type_size(&x->c->tt, pt, &ok);
            if (ok && sz == e)
                return mkv(V_BV, r, 64, false);
            if (!ok || !sz || !e)
                return unsup(x, "$len of a pointer to a type of zero or unknown size, cast from another");
            rem = ps_fresh(&x->ps, PS_BV, 64);
            push_hy(s, op2(x, PS_BVULT, rem, ps_bvc(&x->ps, 64, e)));
            push_hy(s, op2(x, PS_BVULE, r, ps_bvc(&x->ps, 64, (UINT64_MAX - e) / e)));     /* an object is under 2^64 bytes, so the product does not wrap */
            return mkv(V_BV, op2(x, PS_BVUDIV, op2(x, PS_BVADD, op2(x, PS_BVMUL, r, ps_bvc(&x->ps, 64, e)), rem), ps_bvc(&x->ps, 64, sz)), 64, false);
        }
    }
    case TO_SLICEEQ: return ev_slice(x, s, n);
    default: return unsup(x, "the %s operation", opn[t->op]);
    }
}
