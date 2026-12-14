/* prove_split.c - --prove: a record stored by value becomes one scalar store per leaf (docs/PROVE_STRUCT_COPY_PLAN.md, S1-S4).
 *
 * The first step of run_prove (tcfg.c), so no other consumer of the graph sees the rewrite and no flag decides it.  A statement
 * `dst = *src` (type record) and a local `struct T t = *src` become one store `dst.leaf = src.leaf` per leaf, in member order,
 * a pointer leaf too (the scalar pointer-field store the prover already has).  Each leaf is its own array, read once and written
 * once, and C allows only exact overlap or none (6.5.16.1p3), so no ordering rule is needed.  A record call result as the source
 * (`dst = f(args)`, `struct T t = f(args)`) is the call as a statement, then the same stores from a fresh local (C1).  What the prover knows of a scalar
 * store (poison, dead stores, windows, loop-head staleness) therefore holds for a copy without a rule of its own.  The pass appends
 * nodes and replaces statements; run_prove overwrites what it leaves unplaced (cfg_compact) before the prover walks the table. */
#include "c/prove_int.h"

typedef struct SpLeaf {
    uint32_t off;
    TypeId ty;
} SpLeaf;

typedef struct Sp {
    Cfg *L;
    U32Vec out;             /* the statements that replace one */
    bool fail;              /* an address holds a comma: the statement stays */
    uint32_t r1;            /* the replaced statement's root tag */
    bool seq;               /* the replaced statement's sequence flag (cfg_root_reg), given to each statement pushed */
} Sp;

static bool sp_q(Cfg *L, TypeId t)
{
    return tquals(L->e->c, t) & (TQ_VOLATILE | TQ_ATOMIC);
}

/* The leaves of record type rty at byte offset base, in order: counted in *n, and written to lf when it is not NULL (count first,
 * then emit).  false: the record cannot be split. */
static bool sp_leaves(Cfg *L, TypeId rty, uint32_t base, SpLeaf *lf, unsigned *n)
{
    TypeTable *tt = &L->e->c->tt;
    const Record *r = type_record(tt, rty);
    uint32_t i;
    if (!r || !(r->flags & RF_COMPLETE) || (r->flags & (RF_UNION | RF_PACKED | RF_VLA | RF_VMOD)))
        return false;
    for (i = 0; i < r->nfields; i++) {
        const Field *f = &tt->fields.data[r->fields + i];
        uint32_t off = base + (uint32_t)(f->off_bits / 8);
        if (f->flags & FF_BITFIELD)
            return false;
        if (type_is_record(tt, f->ty)) {
            if (sp_q(L, f->ty) || !sp_leaves(L, type_record(tt, f->ty)->ty, off, lf, n))
                return false;
            continue;
        }
        if (!(type_is_integer(tt, f->ty) || type_ckind(tt, f->ty) == TY_PTR) || sp_q(L, f->ty))
            return false;
        if (lf) {
            lf[*n].off = off;
            lf[*n].ty = f->ty;
        }
        (*n)++;
    }
    return true;
}

/* The leaves of record type ty in a new array (the caller frees it); their count, 0 (and no array): the record is not split, or has
 * none (no store would carry the addresses' goals). */
static unsigned sp_leaf_list(Cfg *L, TypeId ty, SpLeaf **lf)
{
    TypeId rty = type_record(&L->e->c->tt, ty)->ty;
    unsigned n = 0;
    *lf = NULL;
    if (!sp_leaves(L, rty, 0, NULL, &n) || !n)
        return 0;
    *lf = xcalloc(n, sizeof **lf);
    n = 0;
    sp_leaves(L, rty, 0, *lf, &n);
    return n;
}

/* A side effect (a va_arg is one: it advances the list). */
static bool sp_effect(int op)
{
    return op == TO_CALL || op == TO_STORE || op == TO_POST || op == TO_INTRIN || op == TO_ASM || op == TO_VA;
}

/* An integer read from memory (not a register or a whole object) that an earlier leaf store may change, so it is read once, first.
 * A pointer read is not: only a pointer leaf store changes a pointer cell, and the prover then refuses a later read through that cell. */
static bool sp_mem_load(Cfg *L, uint32_t n)
{
    const TNode *t = nd(L, n);
    int k;
    if (t->op != TO_LOAD || !type_is_integer(&L->e->c->tt, t->ty))
        return false;
    k = nd(L, kid(L, n, 0))->op;
    return k != TO_REG && k != TO_SYM;
}

/* n must be evaluated once, before the first leaf is stored: an effect, a read of memory, or a comma (which the hoist refuses). */
static bool sp_dirty(Cfg *L, uint32_t n)
{
    const TNode *t = nd(L, n);
    uint32_t j;
    if (t->op == TO_COMMA || sp_effect(t->op) || sp_mem_load(L, n))
        return true;
    for (j = 0; j < t->nkids; j++)
        if (sp_dirty(L, kid(L, n, j)))
            return true;
    return false;
}

/* n rebuilt as a new tree.  hoist: each maximal dirty subtree is evaluated once into a register first, in operand order (a statement
 * pushed on s->out), and only that subtree: a register holding a whole address is a pointer register, which the prover refuses after a
 * call.  A comma reached outside a hoisted subtree sets s->fail: a hoist would move an effect before the comma's left operand. */
static uint32_t sp_rebuild(Sp *s, uint32_t n, bool hoist)
{
    Cfg *L = s->L;
    TNode t = *nd(L, n);
    U32Vec k = {0};
    uint32_t j, r;
    if (hoist) {
        if (!sp_dirty(L, n))
            return n;
        if (sp_effect(t.op) || sp_mem_load(L, n)) {
            r = L->nreg++;
            j = cfg_set_stmt(L, r, t.ty, n);
            cfg_tag(L, j, r + 1, false);
            vec_push(&s->out, j);
            return cfg_reg_load(L, r, t.ty, t.loc);
        }
        if (t.op == TO_COMMA) {
            s->fail = true;
            return n;
        }
    }
    for (j = 0; j < t.nkids; j++)
        vec_push(&k, sp_rebuild(s, kid(L, n, j), hoist));
    r = cfg_clone(L, t, k.data, k.len);
    vec_free(&k);
    return r;
}

static uint32_t sp_leaf_lv(Sp *s, uint32_t base, const SpLeaf *l, SrcLoc loc)
{
    uint32_t b = sp_rebuild(s, base, false);
    return cfg_newn(s->L, TO_FIELD, l->ty, loc, (int64_t)l->off, &b, 1);
}

static void sp_push(Sp *s, uint32_t n)
{
    vec_push(&s->out, n);
    cfg_tag(s->L, n, s->r1, s->seq);
}

/* One statement `dst.leaf = src.leaf` per leaf, in order; each side is a fresh copy of its tree. */
static void sp_stores(Sp *s, uint32_t dst, uint32_t src, const SpLeaf *lf, unsigned nl, SrcLoc loc)
{
    unsigned j;
    for (j = 0; j < nl; j++) {
        uint32_t ka[2], st, f = sp_leaf_lv(s, src, &lf[j], loc);
        ka[0] = sp_leaf_lv(s, dst, &lf[j], loc);
        ka[1] = cfg_newn(s->L, TO_LOAD, lf[j].ty, loc, 0, &f, 1);
        st = cfg_newn(s->L, TO_STORE, lf[j].ty, loc, 0, ka, 2);
        sp_push(s, cfg_newn(s->L, TO_EXPRSTMT, 0, loc, 0, &st, 1));
    }
}

/* An lvalue held in a register is not one the leaf walk can name. */
static bool sp_in_reg(Cfg *L, uint32_t n)
{
    while (nd(L, n)->op == TO_FIELD)
        n = kid(L, n, 0);
    return nd(L, n)->op == TO_REG;
}

/* The declaration decl without its initialiser, pushed; the symbol node naming its object. */
static uint32_t sp_decl(Sp *s, const TNode *decl)
{
    TNode d = *decl, sy = *decl;
    sp_push(s, cfg_clone(s->L, d, NULL, 0));
    sy.op = TO_SYM;
    sy.pun = 0;
    sy.width = 0;
    sy.val = 0;
    return cfg_clone(s->L, sy, NULL, 0);
}

/* dst = *src (v: the load) leaf by leaf; decl: the local declaration whose object dst names (dst is TN then).  false: left alone. */
static bool sp_copy(Sp *s, uint32_t dst, uint32_t v, TypeId ty, SrcLoc loc, const TNode *decl)
{
    Cfg *L = s->L;
    uint32_t src;
    SpLeaf *lf;
    unsigned nl;
    if (nd(L, v)->op != TO_LOAD || sp_q(L, ty) || sp_q(L, nd(L, kid(L, v, 0))->ty))
        return false;
    src = kid(L, v, 0);
    if (sp_in_reg(L, src) || (dst != TN && (sp_q(L, nd(L, dst)->ty) || sp_in_reg(L, dst))))
        return false;
    if (!(nl = sp_leaf_list(L, ty, &lf)))
        return false;
    if (dst != TN)
        dst = sp_rebuild(s, dst, true);
    src = sp_rebuild(s, src, true);
    if (decl)
        dst = sp_decl(s, decl);
    sp_stores(s, dst, src, lf, nl, loc);
    free(lf);
    return !s->fail;
}

/* The call's body runs before or after each other evaluation of the expression (6.5.2.2p10), and the split fixes one order: so the
 * destination's address must be the same in both.  n reads no memory the callee could write (a plain symbol: the prover refuses a
 * global, a static and an address-taken int local, so the callee cannot reach one), has no effect and no control flow.  A pointer read
 * counts too: the split's clone of it would run after the call.  A register is not plain: a `?:`, `&&`, `||` or statement expression
 * is one after lowering (none is left in a placed tree, but an asm's operands, which the split never walks), and the statements that fill it are roots of their own,
 * sharing nothing with the call, that hold the memory read or the effect these tests refuse. */
static bool sp_inert(Cfg *L, uint32_t n)
{
    const TNode *t = nd(L, n);
    uint32_t j;
    switch (t->op) {
    case TO_COMMA:
        return false;
    case TO_LOAD: {
        int k = nd(L, kid(L, n, 0))->op;
        if (k != TO_SYM)
            return false;
        break;
    }
    default:
        if (sp_effect(t->op))
            return false;
    }
    for (j = 0; j < t->nkids; j++)
        if (!sp_inert(L, kid(L, n, j)))
            return false;
    return true;
}

/* The call's arguments assign nothing and hold no control flow: an assignment or an increment (a TO_POST wraps its store, so the
 * store is what is found) there is unsequenced with a read in the destination's address (`d[i] = mk(i++)`), which the split would
 * otherwise stop the prover from seeing (a call in an argument is not one).  A register read is plain: when the arguments hold one,
 * lowering (tcfg.c, rebuild) has spilled every read of the destination into a register too, which sp_inert refuses, so the statements
 * that fill it meet a destination that reads nothing (`t = mk(c ? 1 : 0)`; the *_refused cases of tests/prove/struct_call.c hold the
 * other side). */
static bool sp_plain_args(Cfg *L, uint32_t n)
{
    const TNode *t = nd(L, n);
    uint32_t j;
    if (t->op == TO_STORE || t->op == TO_INTRIN || t->op == TO_ASM || t->op == TO_COMMA || t->op == TO_VA)
        return false;
    for (j = 0; j < t->nkids; j++)
        if (!sp_plain_args(L, kid(L, n, j)))
            return false;
    return true;
}

/* A record-typed call result stored to dst, or initialising the local decl (C1): the call runs as a statement of its own, its value
 * discarded (prove_call), and dst takes one store per leaf from a fresh local the call leaves (a declaration alone leaves a local
 * free, and the call's havoc of every field array makes it a fresh value per execution).  A declaration takes the same path, so the
 * stores overwrite the declared local after a call that was given its address.  A brace list's call is an `elem`, not a call. */
static bool sp_callres(Sp *s, uint32_t dst, uint32_t call, TypeId ty, SrcLoc loc, const TNode *decl)
{
    Cfg *L = s->L;
    unsigned nl;
    SpLeaf *lf;
    TNode d, sy;
    CSym cs;
    uint32_t es, tmp;
    if (nd(L, call)->op != TO_CALL || nd(L, call)->pun || sp_q(L, ty))
        return false;
    if (!decl && (sp_in_reg(L, dst) || sp_q(L, nd(L, dst)->ty) || !sp_inert(L, dst) || !sp_plain_args(L, call)))
        return false;
    if (!(nl = sp_leaf_list(L, ty, &lf)))
        return false;
    if (decl)
        dst = sp_decl(s, decl);
    memset(&cs, 0, sizeof cs);
    cs.kind = CS_OBJ;
    cs.ty = ty;
    cs.loc = loc;
    cs.name = csym(L->e->c, nd(L, call)->sym)->name;   /* named after the callee, so a message about the temporary names the function */
    memset(&d, 0, sizeof d);
    d.op = TO_LOCAL;
    d.ty = ty;
    d.loc = loc;
    d.sym = csym_new(L->e->c, false, &cs);
    sy = d;
    sy.op = TO_SYM;
    sp_push(s, cfg_clone(L, d, NULL, 0));
    es = cfg_newn(L, TO_EXPRSTMT, 0, loc, 0, &call, 1);
    sp_push(s, es);
    tmp = cfg_clone(L, sy, NULL, 0);
    sp_stores(s, dst, tmp, lf, nl, loc);
    free(lf);
    return !s->fail;
}

/* The statements that replace st appended to out; false: st stays. */
static bool sp_stmt(Cfg *L, uint32_t st, U32Vec *out)
{
    const TNode *t = nd(L, st);
    TypeTable *tt = &L->e->c->tt;
    Sp s;
    bool ok = false;
    memset(&s, 0, sizeof s);
    s.L = L;
    s.r1 = cfg_root_reg(L, st, &s.seq);
    if (t->op == TO_EXPRSTMT && t->nkids == 1 && nd(L, kid(L, st, 0))->op == TO_STORE) {
        uint32_t x = kid(L, st, 0);
        if (type_is_record(tt, nd(L, x)->ty))
            ok = sp_copy(&s, kid(L, x, 0), kid(L, x, 1), nd(L, x)->ty, nd(L, x)->loc, NULL) ||
                 (!s.fail && sp_callres(&s, kid(L, x, 0), kid(L, x, 1), nd(L, x)->ty, nd(L, x)->loc, NULL));
    } else if (t->op == TO_LOCAL && t->nkids == 1 && type_is_record(tt, t->ty)) {
        TNode d = *t;
        ok = sp_copy(&s, TN, kid(L, st, 0), d.ty, d.loc, &d) || (!s.fail && sp_callres(&s, TN, kid(L, st, 0), d.ty, d.loc, &d));
    }
    if (ok) {
        size_t k;
        for (k = 0; k < s.out.len; k++)
            vec_push(out, s.out.data[k]);
    }
    vec_free(&s.out);
    return ok;
}

void prove_split(Cfg *L, const uint32_t *ord)
{
    uint32_t i;
    for (i = 0; i < L->npl; i++) {
        CBlk *b = &L->b.data[ord[i]];
        U32Vec ns = {0};
        size_t k;
        bool any = false;
        for (k = 0; k < b->st.len; k++)
            if (sp_stmt(L, b->st.data[k], &ns))
                any = true;
            else
                vec_push(&ns, b->st.data[k]);
        if (any) {
            vec_free(&b->st);
            b->st = ns;
        } else
            vec_free(&ns);
    }
}
