/* prove_frame.c - the frame of a field array a loop stores (docs/PROVE_LOOP_ENTRY_PLAN.md, E4 and E5; survey u2, 2026-12-17).
 *
 * A store to one element of a field array need not free the whole array at a loop head: when every store the loop makes to it writes
 * one address that is the same at every iteration, the head's memory is the arrival memory with each such address (the frame) holding
 * a fresh value (frame_mem), and a back edge must give a memory built from the head's by stores at frame addresses only (frame_held). */
#include "c/prove_int.h"
#include "c/prove_walk.h"

/* Is n a variable made at or after the watermark wm (the region start)? */
static bool new_var(const Ps *ps, const PsNode *n, int wm)
{
    (void)ps;
    return n->op == PS_VAR && n->k >= (uint64_t)wm;
}

/* May the target tree n of a store be evaluated once, at the region start, to give the address every iteration writes?  Only constants,
 * operators, and loads of cells the loop leaves kept (a scalar, a pointer entry or cell, an array nothing in the loop stores). */
static bool inv_tree(Ctx *x, uint32_t n, const uint8_t *st)
{
    const TNode *t = nd(x->L, n);
    uint32_t j;
    switch (t->op) {
    case TO_CONST: case TO_SYM:
        return true;
    case TO_LOAD: {
        uint32_t lv = kid(x->L, n, 0);
        const TNode *l = nd(x->L, lv);
        int c;
        if (l->op == TO_SYM) {
            c = slot_of(x, l->sym, false);
            if (c < 0)
                c = pslot_of(x, l->sym, false);
            return c < 0 || !st[c];
        }
        if (l->op != TO_DEREF && l->op != TO_FIELD)
            return false;
        c = store_cell(x, lv);
        if (c < 0 ? !is_ptr(x->c, t->ty) : st[c])       /* a pointer cell nothing in the function stores has no slot */
            return false;
        break;
    }
    case TO_CAST: case TO_UNOP: case TO_BINOP: case TO_PTRADD: case TO_ADDR: case TO_DEREF: case TO_FIELD:
        break;
    default:
        return false;
    }
    for (j = 0; j < t->nkids; j++)
        if (!inv_tree(x, kid(x->L, n, j), st))
            return false;
    return true;
}

/* Are terms a and b the same term?  Terms are not shared by value (every constant is a node of its own), so this compares their shape;
 * a variable is its index.  The terms compared are addresses, a few nodes each. */
static bool same_term(const Ps *ps, PsT a, PsT b)
{
    const PsNode *p, *q;
    if (a == b)
        return true;
    if (!a || !b)
        return false;
    p = ps_at(ps, a);
    q = ps_at(ps, b);
    return p->op == q->op && p->sort == q->sort && p->w == q->w && p->k == q->k && same_term(ps, p->a, q->a) && same_term(ps, p->b, q->b) &&
           same_term(ps, p->c, q->c);
}

/* The address store node n writes, evaluated on the scratch state sc (nothing it logs or owes is kept); false when it is not the same
 * at every iteration: a tree that reads what the loop changes, a term over a variable made at or after the region start (wm), or a refusal. */
static bool inv_addr(Ctx *x, St *sc, uint32_t n, size_t c, const uint8_t *st, size_t wm, Addr *out)
{
    Cfg *L = x->L;
    uint32_t lv = kid(L, n, 0), d = lv, off = 0, gn = x->gnode;
    const Contract *pool = x->pool;
    const Val *args = x->args;
    bool atens = x->atens, inspec = x->inspec;
    size_t g = x->goals.len, a = x->acc.len, k = x->kills.len;
    jmp_buf save;
    volatile bool ok = false;
    if (!inv_tree(x, lv, st))
        return false;
    memcpy(&save, &x->jb, sizeof save);
    if (!setjmp(x->jb)) {
        Val p;
        p = store_ptr(x, sc, lv, &d, &off);
        if (p.k == V_PTR && (int)x->sl.len + farr_of(x, p.al, off) == (int)c) {
            PsSet seen = {0};
            *out = aaddr(x, sc, p, off);
            ok = !(out->slot && ps_any(&x->ps, &seen, out->slot, new_var, (int)wm)) && !ps_any(&x->ps, &seen, out->idx, new_var, (int)wm);
            ps_set_free(&seen);
        }
    }
    memcpy(&x->jb, &save, sizeof save);
    x->L = L;
    x->pool = pool;
    x->args = args;
    x->atens = atens;
    x->inspec = inspec;
    x->gnode = gn;
    x->goals.len = g;
    x->acc.len = a;
    x->kills.len = k;
    return ok;
}

/* The memory of field array cell c at the head of a loop whose stores to it all write one address each (the same at every iteration):
 * the arrival memory with each such address holding a fresh value; 0 when some store's address varies.  Sound because the loop writes
 * nowhere else, and each frame address is a term over variables older than the region (inv_addr), so one value for every iteration.
 * A store a sibling may poison (seq_pois gives the cell a fresh value, which no frame describes) gives no frame.
 * h receives the distinct addresses, the frame a back edge is checked against. */
PsT frame_mem(Ctx *x, const St *s, size_t c, const uint8_t *in, const uint8_t *st, size_t wm, HeadRef *h)
{
    const El *e = x->L->e;
    St *sc = st_copy(x, s);
    VEC(Addr) ads = {0};
    PsT m = s->loc[c];
    uint32_t i;
    size_t j;
    bool ok = true;
    for (i = 0; ok && i < e->nodes.len; i++) {
        Addr ad;
        bool dup = false;
        if (!in[i] || e->nodes.data[i].op != TO_STORE || store_cell(x, e->kids.data[e->nodes.data[i].kid0]) != (int)c)
            continue;
        if (!(ok = !seq_poisons(x, i, (int)c) && inv_addr(x, sc, i, c, st, wm, &ad)))
            break;
        for (j = 0; j < ads.len; j++)
            dup |= same_term(&x->ps, ads.data[j].slot, ad.slot) && same_term(&x->ps, ads.data[j].idx, ad.idx);
        if (!dup)
            vec_push(&ads, ad);
    }
    ok = ok && m;
    for (j = 0; ok && j < ads.len; j++)
        m = mem_put(x, m, ads.data[j], ps_fresh(&x->ps, PS_BV, x->fa.data[c - x->sl.len].w));
    if (ok) {
        h->fr[c] = xa(x, ads.len * sizeof(Addr));
        memcpy(h->fr[c], ads.data, ads.len * sizeof(Addr));
        h->nfr[c] = ads.len;
    }
    vec_free(&ads);
    return ok ? m : 0;
}

/* Is memory term m, a back edge's value of field array cell c, built from the head's memory h->v[c] only by stores at the frame
 * addresses: the head's memory itself; a store (mem_put) at a frame address of such a memory; or an ite of two such.  Then the loop wrote
 * nowhere else, whatever it wrote and whichever path it took; any other term (a fresh memory, a store elsewhere) is refused.  ok holds the
 * nodes already accepted (terms are DAGs); frame_held starts it. */
static bool held(Ctx *x, const HeadRef *h, size_t c, PsT m, PsSet *ok)
{
    PsNode n;
    PsT base;
    Addr ad;
    size_t j;
    bool good = false;
    if (m == h->v[c] || *ps_set_at(ok, m))
        return true;
    n = *ps_at(&x->ps, m);
    if (n.op == PS_ITE) {
        good = held(x, h, c, n.b, ok) && held(x, h, c, n.c, ok);
    } else if (mem_unput(x, m, &base, &ad)) {
        for (j = 0; !good && j < h->nfr[c]; j++)
            good = same_term(&x->ps, h->fr[c][j].slot, ad.slot) && same_term(&x->ps, h->fr[c][j].idx, ad.idx);
        good = good && held(x, h, c, base, ok);
    }
    if (good)
        *ps_set_at(ok, m) = 1;
    return good;
}

bool frame_held(Ctx *x, const HeadRef *h, size_t c, PsT m)
{
    PsSet ok = {0};
    bool good = held(x, h, c, m, &ok);
    ps_set_free(&ok);
    return good;
}
