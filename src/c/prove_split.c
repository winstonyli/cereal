/* prove_split.c - --prove: a record stored by value becomes one scalar store per leaf (docs/PROVE_STRUCT_COPY_PLAN.md, S1-S4).
 *
 * The first step of run_prove (tcfg.c), so no other consumer of the graph sees the rewrite and no flag decides it.  A statement
 * `dst = *src` (type record) and a local `struct T t = *src` become one store `dst.leaf = src.leaf` per leaf, in member order,
 * a pointer leaf too (the scalar pointer-field store the prover already has).  Each leaf is its own array, read once and written
 * once, and C allows only exact overlap or none (6.5.16.1p3), so no ordering rule is needed.  What the prover knows of a scalar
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
    bool seq;
} Sp;

static bool sp_q(Cfg *L, TypeId t)
{
    return tquals(L->e->c, t) & (TQ_VOLATILE | TQ_ATOMIC);
}

/* The leaves of record type rty at byte offset base, in order: counted in *n, and written to lf when it is not NULL (count first,
 * then emit).  NULL, or why not. */
static const char *sp_leaves(Cfg *L, TypeId rty, uint32_t base, SpLeaf *lf, unsigned *n)
{
    TypeTable *tt = &L->e->c->tt;
    const Record *r = type_record(tt, rty);
    uint32_t i;
    if (!r || !(r->flags & RF_COMPLETE) || (r->flags & (RF_UNION | RF_PACKED | RF_VLA | RF_VMOD)))
        return "rec";
    for (i = 0; i < r->nfields; i++) {
        const Field *f = &tt->fields.data[r->fields + i];
        uint32_t off = base + (uint32_t)(f->off_bits / 8);
        const char *why;
        if (f->flags & FF_BITFIELD)
            return "bitfield";
        if (type_is_record(tt, f->ty)) {
            if (sp_q(L, f->ty))
                return "qual";
            if ((why = sp_leaves(L, type_record(tt, f->ty)->ty, off, lf, n)))
                return why;
            continue;
        }
        if (!(type_is_integer(tt, f->ty) || type_ckind(tt, f->ty) == TY_PTR) || sp_q(L, f->ty))
            return "nonint";
        if (lf) {
            lf[*n].off = off;
            lf[*n].ty = f->ty;
        }
        (*n)++;
    }
    return NULL;
}

/* A side effect (a va_arg is one: it advances the list). */
static bool sp_effect(int op)
{
    return op == TO_CALL || op == TO_STORE || op == TO_POST || op == TO_INTRIN || op == TO_ASM || op == TO_STMTEXPR || op == TO_VA;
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

/* An lvalue held in a register is not one the leaf walk can name. */
static bool sp_in_reg(Cfg *L, uint32_t n)
{
    while (nd(L, n)->op == TO_FIELD)
        n = kid(L, n, 0);
    return nd(L, n)->op == TO_REG;
}

/* dst = *src (v: the load) leaf by leaf; decl: the local declaration whose object dst names (dst is TN then).  false: left alone. */
static bool sp_copy(Sp *s, uint32_t dst, uint32_t v, TypeId ty, SrcLoc loc, const TNode *decl)
{
    Cfg *L = s->L;
    uint32_t src, j;
    SpLeaf *lf;
    unsigned nl = 0;
    if (nd(L, v)->op != TO_LOAD || sp_q(L, ty) || sp_q(L, nd(L, kid(L, v, 0))->ty))
        return false;
    src = kid(L, v, 0);
    if (sp_in_reg(L, src) || (dst != TN && (sp_q(L, nd(L, dst)->ty) || sp_in_reg(L, dst))))
        return false;
    if (sp_leaves(L, type_record(&L->e->c->tt, ty)->ty, 0, NULL, &nl))
        return false;
    lf = xcalloc(nl, sizeof *lf);
    nl = 0;
    sp_leaves(L, type_record(&L->e->c->tt, ty)->ty, 0, lf, &nl);
    if (dst != TN)
        dst = sp_rebuild(s, dst, true);
    src = sp_rebuild(s, src, true);
    if (decl) {
        TNode d = *decl, sy = *decl;
        d.nkids = 0;
        sp_push(s, cfg_clone(L, d, NULL, 0));
        sy.op = TO_SYM;
        sy.pun = 0;
        sy.width = 0;
        sy.val = 0;
        dst = cfg_clone(L, sy, NULL, 0);
    }
    for (j = 0; j < nl; j++) {
        uint32_t ka[2], st, f = sp_leaf_lv(s, src, &lf[j], loc);
        ka[0] = sp_leaf_lv(s, dst, &lf[j], loc);
        ka[1] = cfg_newn(L, TO_LOAD, lf[j].ty, loc, 0, &f, 1);
        st = cfg_newn(L, TO_STORE, lf[j].ty, loc, 0, ka, 2);
        sp_push(s, cfg_newn(L, TO_EXPRSTMT, 0, loc, 0, &st, 1));
    }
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
            ok = sp_copy(&s, kid(L, x, 0), kid(L, x, 1), nd(L, x)->ty, nd(L, x)->loc, NULL);
    } else if (t->op == TO_LOCAL && t->nkids == 1 && type_is_record(tt, t->ty)) {
        TNode d = *t;
        ok = sp_copy(&s, TN, kid(L, st, 0), d.ty, d.loc, &d);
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
