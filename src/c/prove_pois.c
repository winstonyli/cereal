/* prove_pois.c - indeterminately sequenced siblings in --prove (docs/PROVE_UNSEQ_PLAN.md T2, decision j1).  A call's body is
 * sequenced neither before nor after the accesses of its sibling operands (6.5.2.2p10), and initializer elements run in any order
 * (6.7.9p23): either order is allowed, none is undefined.  So an access that a sibling may write is poisoned: it reads a fresh
 * value, a store to it is havoced after its goals, and a call's contract sees fresh arrays for what a sibling may write.  What then
 * proves holds in every order, with no goal and no refusal. */
#include "c/prove_int.h"

typedef uint64_t Wd;

static void set(Wd *b, size_t c) { b[c / 64] |= (Wd)1 << (c % 64); }

/* The cells a call may write: every field array, as the state havocs after one (prove_call.c), since the callee may reach any
 * allocation through an alias it kept or an address stored earlier, not only through its arguments. */
static void call_writes(Ctx *x, Wd *b)
{
    size_t i;
    for (i = 0; i < x->fa.len; i++)
        set(b, x->sl.len + i);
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

/* The roots the lowering made to fill each register (cfg_root_reg), as lists: register r's are rr[rs[r] .. rs[r + 1]). */
typedef struct Roots { uint32_t *rs, *rr; uint32_t nreg; } Roots;

/* The register a node n = TO_LOAD(TO_REG r) loads, r + 1; 0 for any other node. */
static uint32_t loads_reg(Ctx *x, uint32_t n)
{
    const TNode *t = nd(x->L, n);
    if (t->op != TO_LOAD || nd(x->L, kid(x->L, n, 0))->op != TO_REG)
        return 0;
    return (uint32_t)nd(x->L, kid(x->L, n, 0))->val + 1;
}

/* Appends n's subtree to ord in post order, a register load followed by the roots that fill it as if they were its kids (they
 * nest, so this is acyclic). */
static void post(Ctx *x, const Roots *R, uint32_t n, uint8_t *seen, uint32_t *ord, size_t *no)
{
    uint32_t j, r;
    if (n == TN || seen[n])
        return;
    seen[n] = 1;
    for (j = 0; j < nd(x->L, n)->nkids; j++)
        post(x, R, kid(x->L, n, j), seen, ord, no);
    if ((r = loads_reg(x, n)) && r <= R->nreg)
        for (j = R->rs[r - 1]; j < R->rs[r]; j++)
            post(x, R, R->rr[j], seen, ord, no);
    ord[(*no)++] = n;
}

/* dst[n] |= src[k] for each kid k of n, and each root of the register n loads. */
static void from_kids(Ctx *x, const Roots *R, uint32_t n, Wd *dst, const Wd *src, size_t nw, bool down)
{
    uint32_t j, r, m = nd(x->L, n)->nkids, nr = (r = loads_reg(x, n)) && r <= R->nreg ? R->rs[r] - R->rs[r - 1] : 0;
    size_t q;
    for (j = 0; j < m + nr; j++) {
        uint32_t k = j < m ? kid(x->L, n, j) : R->rr[R->rs[r - 1] + j - m];
        if (k != TN)
            for (q = 0; q < nw; q++) {
                if (down)
                    dst[k * nw + q] |= src[n * nw + q];
                else
                    dst[n * nw + q] |= src[k * nw + q];
            }
    }
}

/* Over the register graph (the roots that fill a register taken as kids of its load): extends x->eff through register loads, so
 * an initializer that only loads a register is evaluated when the roots that fill it store or call (T3), then fills x->pois: per
 * node, the cells an indeterminately sequenced sibling may write.  w (what a subtree may write: its stores'
 * cells, an unknown target meaning every cell, and its calls'), cw (what its calls may write) are built kids first; then each
 * operation with unsequenced operands marks every other operand with an operand's cw (sub: it reaches each node under the
 * operand) and the calls under each operand with the others' w (cm: a call's contract), and each initializer list marks every
 * other element with an element's w; the marks are pushed down parents first.  A register load stands for the roots that fill
 * it (T3): its sets are theirs, and a mark on it reaches them.  Only the nodes the walk evaluates take part (x->live).  A noreturn
 * call is one more cell, its kill, which it alone writes (r2): cw[n]'s kills are those under n, and sub[n]'s those a sibling may
 * run (seq_dead). */
void seq_mark(Ctx *x)
{
    El *e = x->L->e;
    size_t nb = x->sl.len + x->fa.len, nc = nb, nw, nn = e->nodes.len, i, q, p, no = 0;
    Wd *w, *cw, *sub, *cm, *t2;
    uint32_t *ord, *cur, r1;
    uint8_t *seen;
    Roots R;
    bool sq;
    R.nreg = x->L->nreg;
    R.rs = xa(x, (R.nreg + 1) * sizeof *R.rs);
    cur = xa(x, (R.nreg + 1) * sizeof *cur);
    R.rr = xa(x, (nn ? nn : 1) * sizeof *R.rr);
    x->live = xa(x, nn ? nn : 1);   /* only the nodes the walk evaluates: a dead one (a construct the lowering rebuilt) would mark the
                                     * live kids it shares with nothing that runs */
    for (q = 0; q < x->L->npl; q++)
        mark_block(x, x->live, x->ord[q]);
    for (i = 0; i < nn; i++)        /* register r's roots at rr[rs[r] .. rs[r + 1]) */
        if (x->live[i] && (r1 = cfg_root_reg(x->L, (uint32_t)i, &sq)) && r1 <= R.nreg)
            R.rs[r1]++;
    for (q = 0; q < R.nreg; q++)
        cur[q + 1] = R.rs[q + 1] += R.rs[q];
    for (i = 0; i < nn; i++)
        if (x->live[i] && (r1 = cfg_root_reg(x->L, (uint32_t)i, &sq)) && r1 <= R.nreg)
            R.rr[cur[r1 - 1]++] = (uint32_t)i;
    ord = xa(x, (nn ? nn : 1) * sizeof *ord);
    seen = xa(x, nn ? nn : 1);
    for (i = 0; i < nn; i++)
        if (x->live[i])
            post(x, &R, (uint32_t)i, seen, ord, &no);
    x->kcell = xa(x, (nn ? nn : 1) * sizeof *x->kcell);
    for (p = 0; p < no; p++) {      /* effects() through registers: a load has its roots' (their values': the register store is none) */
        uint32_t n = ord[p], j;
        unsigned f = x->eff[n];
        if (e->nodes.data[n].op == TO_CALL && call_noret(x, &e->nodes.data[n]))
            x->kcell[n] = (uint32_t)nc++ + 1;       /* a kill cell, after the slots and field arrays */
        for (j = 0; j < e->nodes.data[n].nkids; j++)
            if (kid(x->L, n, j) != TN)
                f |= x->eff[kid(x->L, n, j)];
        if ((r1 = loads_reg(x, n)) && r1 <= R.nreg)
            for (q = R.rs[r1 - 1]; q < R.rs[r1]; q++) {
                uint32_t rt = R.rr[q];
                if (e->nodes.data[rt].op == TO_EXPRSTMT)
                    rt = kid(x->L, rt, 0);
                if (e->nodes.data[rt].op == TO_STORE && nd(x->L, kid(x->L, rt, 0))->op == TO_REG)
                    rt = kid(x->L, rt, 1);
                f |= x->eff[rt];
            }
        x->eff[n] = (uint8_t)f;
    }
    for (p = 0; p < no; p++)        /* only a call or an initializer list has indeterminately sequenced siblings */
        if (e->nodes.data[ord[p]].op == TO_CALL || (e->nodes.data[ord[p]].op == TO_LOCAL && e->nodes.data[ord[p]].nkids > 1))
            break;
    if (!nc || p == no)
        return;
    nw = (nc + 63) / 64;
    w = xa(x, nn * nw * sizeof *w);
    cw = xa(x, nn * nw * sizeof *cw);
    sub = xa(x, nn * nw * sizeof *sub);
    cm = xa(x, nn * nw * sizeof *cm);
    t2 = xa(x, 2 * nw * sizeof *t2);
    for (p = 0; p < no; p++) {      /* kids, and a register's roots, before the node */
        const TNode *t;
        i = ord[p];
        t = &e->nodes.data[i];
        from_kids(x, &R, (uint32_t)i, w, w, nw, false);
        from_kids(x, &R, (uint32_t)i, cw, cw, nw, false);
        if (t->op == TO_CALL)
            call_writes(x, cw + i * nw);
        if (x->kcell[i])
            set(cw + i * nw, x->kcell[i] - 1);
        if (t->op == TO_STORE) {
            int c = store_cell(x, e->kids.data[t->kid0]);
            if (c >= 0)
                set(w + i * nw, (size_t)c);
            else
                for (q = 0; q < nb; q++)
                    set(w + i * nw, q);
        }
        for (q = 0; q < nw; q++)
            w[i * nw + q] |= cw[i * nw + q];
        if (t->op == TO_LOCAL)
            others(x, (uint32_t)i, w, sub, nw, t2, t2 + nw);
        else if (t->nkids > 1) {    /* every operation the walk evaluates with two operands runs them unsequenced (an extra mark only costs a proof) */
            others(x, (uint32_t)i, cw, sub, nw, t2, t2 + nw);
            others(x, (uint32_t)i, w, cm, nw, t2, t2 + nw);
        }
    }
    for (p = no; p-- > 0;) {        /* the node before its kids and its register's roots */
        i = ord[p];
        from_kids(x, &R, (uint32_t)i, sub, sub, nw, true);
        from_kids(x, &R, (uint32_t)i, cm, cm, nw, true);
        if (e->nodes.data[i].op == TO_CALL)
            for (q = 0; q < nw; q++)
                sub[i * nw + q] |= cm[i * nw + q];
    }
    x->pois = sub;
    x->pcw = cw;
    x->pnw = nw;
}

/* cur, the value of cell c at node n, or a fresh one when a sibling of n may write c. */
PsT seq_pois(Ctx *x, uint32_t n, int c, PsT cur)
{
    char nm[24];
    if (!x->pois || !seqon(x) || c < 0)
        return cur;
    if (!x->live[n])                /* guard: seq_mark left this node's marks empty */
        unsup(x, "internal: poison read at node %u, which seq_mark took as dead", n);
    if (!(x->pois[n * x->pnw + (size_t)c / 64] >> (c % 64) & 1))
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
