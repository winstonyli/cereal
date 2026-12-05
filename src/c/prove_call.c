/* prove_call.c - a call in --prove: its arguments, what it owes the callee's contract, and its havoc and result under that
 * contract (docs/PROVE_CALLS_FIELDS_PLAN.md).  Split from prove_vc.c (docs/PROVE_UNSEQ_PLAN.md, size guard). */
#include "c/prove_int.h"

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

/* Whether call node t never returns (its callee is declared noreturn; an indirect call refuses). */
bool call_noret(Ctx *x, const TNode *t)
{
    return !t->pun && (csym(x->c, t->sym)->flags & CSF_NORETURN) != 0;
}

Val prove_call(Ctx *x, St *s, uint32_t n)
{
    const TNode *t = nd(x->L, n);
    const Contract *k;
    uint32_t na = t->nkids, j;
    Val *a, *bp, r;
    TypeId *orec;
    PsT *keep;
    uint32_t *lo, *hi, a0 = ACCN(x);
    bool vd, usable, noret, sg = false, opaque = false;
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
    lo = xa(x, (na ? na : 1) * sizeof *lo);
    hi = xa(x, (na ? na : 1) * sizeof *hi);
    for (j = 0; j < na; j++) {
        uint32_t fld, d, off;
        lo[j] = ACCN(x);
        if (opaque_arg(x, kid(x->L, n, j), &fld)) {       /* an interior address: only its base pointer is a value (b1 below) */
            if (is_ptr(x->c, nd(x->L, fld)->ty))
                return unsup(x, "the address of a pointer field");
            bp[j] = field_base(x, s, fld, &d, &off);
            hi[j] = ACCN(x);
            orec[j] = rec_of(x, nd(x->L, fld)->ty);
            a[j] = mkv(V_VOID, 0, 0, false);
            opaque = true;
            continue;
        }
        a[j] = ev(x, s, kid(x->L, n, j));
        hi[j] = ACCN(x);
        if (a[j].k != V_PTR)
            a[j] = bv(x, a[j]);
        bp[j] = a[j];
        orec[j] = a[j].k == V_PTR ? x->al.data[a[j].al].rec : 0;
    }
    seq_check(x, s, t->loc, lo, hi, na, -1);       /* the arguments are unsequenced, and all before the body (6.5.2.2p10) */
    seq_settle(x, a0);
    noret = call_noret(x, t);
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
    keep = xa(x, (x->fa.len ? x->fa.len : 1) * sizeof *keep);
    seq_hide(x, s, n, keep);        /* the contract sees fresh arrays where a sibling may store before or after the body (prove_pois.c) */
    if (usable)
        for (i = 0; i < k->req.len; i++) {
            x->args = a;
            check(x, s, t->loc, fmt_a(x, "requires of %s", name), spec_term(x, s, k->req.data[i], k));
        }
    seq_hide(x, s, n, keep);
    if (usable && !noret)       /* a noreturn callee's ensures never holds after it: nothing follows, and a sibling may run before it */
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
    if (usable && !noret) {
        Val save = x->ret;
        PsT d = seq_dead(x, s, n, false);       /* as check(): on a path a kill ends, the arguments may break the requires */
        x->ret = r;
        seq_hide(x, s, n, keep);        /* the havoced arrays stay free of what the ensures says of a poisoned one */
        x->atens = true;
        for (i = 0; i < k->ens.len; i++) {
            PsT h;
            x->args = a;
            h = spec_term(x, s, k->ens.data[i], k);
            push_hy(s, d ? op2(x, PS_OR, h, d) : h);
        }
        x->atens = false;
        seq_hide(x, s, n, keep);
        x->ret = save;
    }
    if (noret)          /* the path ends at the full expression's end (seq_kill): a sibling may run first */
        seq_die(x, s, n);
    return r;
}
