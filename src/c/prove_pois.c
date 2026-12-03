/* prove_pois.c - indeterminately sequenced siblings in --prove (docs/PROVE_UNSEQ_PLAN.md T2, decision j1).  A call's body is
 * sequenced neither before nor after the accesses of its sibling operands (6.5.2.2p10), and initializer elements run in any order
 * (6.7.9p23): either order is allowed, none is undefined.  So an access that a sibling may write is poisoned: it reads a fresh
 * value, a store to it is havoced after its goals, and a call's contract sees fresh arrays for what a sibling may write.  What then
 * proves holds in every order, with no goal and no refusal. */
#include "c/prove_int.h"

typedef uint64_t Wd;

static void set(Wd *b, size_t c) { b[c / 64] |= (Wd)1 << (c % 64); }

/* The cells call n may write: through each pointer argument, every field array of the allocation it walks from or of a path under
 * it (a call does not re-point a field, so paths are the same allocations after it); one that walks from none, every field array.
 * An integer argument gives the callee nothing to write. */
static void call_writes(Ctx *x, uint32_t n, Wd *b)
{
    uint32_t j;
    size_t i;
    for (j = 0; j < nd(x->L, n)->nkids; j++) {
        uint32_t k = kid(x->L, n, j);
        int r;
        if (k == TN || !is_ptr(x->c, nd(x->L, k)->ty))
            continue;
        r = ptr_root(x, k);
        for (i = 0; i < x->fa.len; i++)
            if (r < 0 || x->fa.data[i].al == r || path_under(x, x->fa.data[i].al, r))
                set(b, x->sl.len + i);
    }
}

/* For each kid k of n: dst[k] |= the union of src over the other kids.  A bit only k holds is the one it must not get back. */
static void others(Ctx *x, uint32_t n, const Wd *src, Wd *dst, size_t nw, Wd *seen, Wd *twice)
{
    uint32_t j, m = nd(x->L, n)->nkids;
    size_t i;
    memset(seen, 0, nw * sizeof *seen);
    memset(twice, 0, nw * sizeof *twice);
    for (j = 0; j < m; j++) {
        uint32_t k = kid(x->L, n, j);
        if (k != TN)
            for (i = 0; i < nw; i++) {
                twice[i] |= seen[i] & src[k * nw + i];
                seen[i] |= src[k * nw + i];
            }
    }
    for (j = 0; j < m; j++) {
        uint32_t k = kid(x->L, n, j);
        if (k != TN)
            for (i = 0; i < nw; i++)
                dst[k * nw + i] |= seen[i] & ~(src[k * nw + i] & ~twice[i]);
    }
}

/* Fills x->pois: per node, the cells an indeterminately sequenced sibling may write.  w (what a subtree may write: its stores'
 * cells, an unknown target meaning every cell, and its calls'), cw (what its calls may write) are built kids first; then each
 * operation with unsequenced operands marks every other operand with an operand's cw (sub: it reaches each node under the
 * operand) and the calls under each operand with the others' w (cm: a call's contract), and each initializer list marks every
 * other element with an element's w; the marks are pushed down parents first. */
void seq_mark(Ctx *x)
{
    El *e = x->L->e;
    size_t nc = x->sl.len + x->fa.len, nw = (nc + 63) / 64, nn = e->nodes.len, i, q;
    Wd *w, *cw, *sub, *cm, *t2;
    if (!nc)
        return;
    w = xa(x, nn * nw * sizeof *w);
    cw = xa(x, nn * nw * sizeof *cw);
    sub = xa(x, nn * nw * sizeof *sub);
    cm = xa(x, nn * nw * sizeof *cm);
    t2 = xa(x, 2 * nw * sizeof *t2);
    for (i = 0; i < nn; i++) {
        const TNode *t = &e->nodes.data[i];
        uint32_t j;
        for (j = 0; j < t->nkids; j++) {
            uint32_t k = e->kids.data[t->kid0 + j];
            if (k != TN)
                for (q = 0; q < nw; q++) {
                    w[i * nw + q] |= w[k * nw + q];
                    cw[i * nw + q] |= cw[k * nw + q];
                }
        }
        if (t->op == TO_CALL)
            call_writes(x, (uint32_t)i, cw + i * nw);
        if (t->op == TO_STORE) {
            int c = store_cell(x, e->kids.data[t->kid0]);
            if (c >= 0)
                set(w + i * nw, (size_t)c);
            else
                for (q = 0; q < nc; q++)
                    set(w + i * nw, q);
        }
        for (q = 0; q < nw; q++)
            w[i * nw + q] |= cw[i * nw + q];
        if (t->nkids > 1 && (t->op == TO_CALL || t->op == TO_BINOP || t->op == TO_CMP || t->op == TO_PTRADD || t->op == TO_STORE)) {
            others(x, (uint32_t)i, cw, sub, nw, t2, t2 + nw);
            others(x, (uint32_t)i, w, cm, nw, t2, t2 + nw);
        } else if (t->op == TO_LOCAL)
            others(x, (uint32_t)i, w, sub, nw, t2, t2 + nw);
    }
    for (i = nn; i-- > 0;) {
        const TNode *t = &e->nodes.data[i];
        uint32_t j;
        for (j = 0; j < t->nkids; j++) {
            uint32_t k = e->kids.data[t->kid0 + j];
            if (k != TN)
                for (q = 0; q < nw; q++) {
                    sub[k * nw + q] |= sub[i * nw + q];
                    cm[k * nw + q] |= cm[i * nw + q];
                }
        }
        if (t->op == TO_CALL)
            for (q = 0; q < nw; q++)
                sub[i * nw + q] |= cm[i * nw + q];
    }
    x->pois = sub;
    x->pnw = nw;
}

/* cur, the value of cell c at node n, or a fresh one when a sibling of n may write c. */
PsT seq_pois(Ctx *x, uint32_t n, int c, PsT cur)
{
    char nm[24];
    if (!x->pois || !seqon(x) || c < 0 || !(x->pois[n * x->pnw + (size_t)c / 64] >> (c % 64) & 1))
        return cur;
    snprintf(nm, sizeof nm, "z%u", x->nfresh++);
    return (size_t)c < x->sl.len ? ps_var(&x->ps, nm, PS_BV, x->sl.data[c].w) : ps_var(&x->ps, nm, PS_ARR, x->fa.data[(size_t)c - x->sl.len].w);
}

/* Call n's contract sees a fresh array for each field array a sibling may write: the first call swaps them in, keeping the state's
 * in keep (zeroed, one per field array), and the second puts the state's back. */
void seq_hide(Ctx *x, St *s, uint32_t n, PsT *keep)
{
    size_t i;
    for (i = 0; i < x->fa.len; i++)
        if (keep[i]) {
            s->mem[i] = keep[i];
            keep[i] = 0;
        } else {
            PsT f = seq_pois(x, n, (int)(x->sl.len + i), s->mem[i]);
            if (f != s->mem[i]) {
                keep[i] = s->mem[i];
                s->mem[i] = f;
            }
        }
}
