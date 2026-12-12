/* prove_pois.c - indeterminately sequenced siblings in --prove (docs/PROVE_UNSEQ_PLAN.md T2, decision j1).  A call's body is
 * sequenced neither before nor after the accesses of its sibling operands (6.5.2.2p10), and initializer elements run in any order
 * (6.7.9p23): either order is allowed, none is undefined.  So an access that a sibling may write is poisoned: it reads a fresh
 * value, a store to it is havoced after its goals, and a call's contract sees fresh arrays for what a sibling may write.  What then
 * proves holds in every order, with no goal and no refusal.
 *
 * The questions are answered on demand (d1), from a numbering of the evaluated tree, so memory stays linear in its size. */
#include "c/prove_int.h"

/* The roots the lowering made to fill each register (cfg_root_reg), as lists: register r's are rr[rs[r] .. rs[r + 1]). */
typedef struct Roots { uint32_t *rs, *rr; uint32_t nreg; } Roots;

/* The graph G: the live nodes, with an edge from each node to its kids, and from a register load to each root that fills the
 * register (T3: the load stands for them).  A node's G-subtree is what evaluating it runs.  Each live node has at most one live
 * kid-parent, so the kid edges form a forest, numbered in pre-order: kid-subtree m is the range [pre m, end m], and a node's kids'
 * ranges tile the rest of its own.  A G-path from k down to w is kid steps joined by load-to-root steps, so w is in k's G-subtree
 * iff one of w's positions (w, and every load among w's G-ancestors) lies in k's range.  Key k lists the positions of the writers
 * it names, sorted: a cell c < nc its stores (a noreturn call's kill cell: that call), then every call, then every store whose
 * cell is unknown (it may write any slot or field array).  A write that never takes effect names no key (unseen). */
struct Pq {
    uint32_t *par, *pre, *end;      /* live kid-parent (TN: a root of the forest), pre-order number, last number under it */
    uint32_t *ls, *ll;              /* the live loads of register r: ll[ls[r] .. ls[r + 1]) */
    uint32_t *ks, *kp;              /* key k's positions: kp[ks[k] .. ks[k + 1]) */
    uint32_t *kn, nkn;              /* the noreturn calls' own pre-order numbers, sorted */
    uint32_t *stamp, *stk, ep;      /* walk scratch: a node is seen in this walk when stamp equals ep */
    size_t nc;                      /* keys nc (calls) and nc + 1 (unknown stores) follow the cells */
};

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

/* Pushes y onto the walk unless this walk has seen it. */
static void visit(struct Pq *q, uint32_t y, uint32_t *out, size_t *no)
{
    if (q->stamp[y] != q->ep) {
        q->stamp[y] = q->ep;
        out[(*no)++] = y;
    }
}

/* Pushes the live loads of the register root y fills, if any. */
static void up_loads(Ctx *x, struct Pq *q, uint32_t y, uint32_t *out, size_t *no)
{
    bool sq;
    uint32_t r = cfg_root_reg(x->L, y, &sq), j;
    if (r && r <= x->L->nreg)
        for (j = q->ls[r - 1]; j < q->ls[r]; j++)
            visit(q, q->ll[j], out, no);
}

/* Writer w's positions into out (w, and the loads among its G-ancestors); returns their count. */
static size_t positions(Ctx *x, struct Pq *q, uint32_t w, uint32_t *out)
{
    size_t no = 0, h = 0;
    q->ep++;
    visit(q, w, out, &no);
    while (h < no) {
        uint32_t y;
        for (y = out[h++]; y != TN; y = q->par[y])
            up_loads(x, q, y, out, &no);
    }
    return no;
}

static int cmpu(const void *a, const void *b)
{
    uint32_t u = *(const uint32_t *)a, v = *(const uint32_t *)b;
    return u < v ? -1 : u > v;
}

/* Whether sorted v[0 .. n) has an element in [lo, hi]. */
static bool in_range(const uint32_t *v, uint32_t n, uint32_t lo, uint32_t hi)
{
    uint32_t a = 0, b = n;
    if (lo > hi)
        return false;
    while (a < b) {
        uint32_t m = a + (b - a) / 2;
        if (v[m] < lo)
            a = m + 1;
        else
            b = m;
    }
    return a < n && v[a] <= hi;
}

/* Whether a noreturn call is sequenced before writer w's effect (a store, a call's body): in w's own kid tree (operands come
 * first), or in an earlier operand of a comma above w.  It runs whenever they do (no kid tree skips an operand: && || ?: are
 * lowered to branches in other trees) and the path ends at it, so w never takes effect: it names no key, and the walk leaves the
 * state alone (seq_unseen), since a sibling walked later may really run before the noreturn call. */
static bool unseen(Ctx *x, uint32_t w)
{
    const struct Pq *q = x->pq;
    uint32_t m, p;
    if (in_range(q->kn, q->nkn, q->pre[w] + 1, q->end[w]))
        return true;
    for (m = w; (p = q->par[m]) != TN; m = p)
        if (nd(x->L, p)->op == TO_COMMA && in_range(q->kn, q->nkn, q->pre[p] + 1, q->pre[m] - 1))
            return true;
    return false;
}

/* The writer keys of node n into keys (at most 2); returns their count. */
static int writer_keys(Ctx *x, uint32_t n, size_t nc, uint32_t *keys)
{
    const TNode *t = nd(x->L, n);
    int k = 0;
    if (t->op == TO_CALL) {
        if (x->kcell[n])            /* its kill alone: what it writes, nobody is left to read */
            keys[k++] = x->kcell[n] - 1;
        else if (!unseen(x, n))
            keys[k++] = (uint32_t)nc;
    } else if (t->op == TO_STORE && !unseen(x, n)) {
        int c = store_cell(x, x->L->e->kids.data[t->kid0]);
        if (c < 0)
            keys[k++] = (uint32_t)nc + 1;
        else if ((size_t)c >= x->sl.len || (x->sl.data[c].kind != SK_REG && x->sl.data[c].kind != SK_PREG))     /* a register slot: no access reads it through seq_pois */
            keys[k++] = (uint32_t)c;
    }
    return k;
}

/* Builds x->pq over the live nodes, ord (post order over G, no of them) and nc cells. */
static void pq_build(Ctx *x, const uint32_t *ord, size_t no, size_t nc)
{
    El *e = x->L->e;
    struct Pq *q = xa(x, sizeof *q);
    size_t nn = e->nodes.len, p, a, nk = nc + 2;
    uint32_t j, r, c = 0, sp, *it, *buf, *fill;
    x->pq = q;
    q->nc = nc;
    q->par = xa(x, nn * sizeof *q->par);
    q->pre = xa(x, nn * sizeof *q->pre);
    q->end = xa(x, nn * sizeof *q->end);
    q->stamp = xa(x, nn * sizeof *q->stamp);
    q->stk = xa(x, nn * sizeof *q->stk);
    it = xa(x, nn * sizeof *it);
    buf = xa(x, nn * sizeof *buf);
    for (p = 0; p < nn; p++)
        q->par[p] = TN;
    for (p = 0; p < no; p++)
        for (j = 0; j < e->nodes.data[ord[p]].nkids; j++) {
            uint32_t k = kid(x->L, ord[p], j);
            if (k == TN)
                continue;
            if (q->par[k] != TN)    /* the ranges would no longer tile: a sibling set would be wrong */
                unsup(x, "internal: node %u shared by two evaluated parents", k);
            q->par[k] = ord[p];
        }
    for (p = 0; p < no; p++) {      /* pre-order over the kid forest */
        if (q->par[ord[p]] != TN)
            continue;
        sp = 0;
        q->stk[sp] = ord[p];
        it[sp++] = 0;
        q->pre[ord[p]] = c++;
        while (sp) {
            uint32_t n = q->stk[sp - 1];
            if (it[sp - 1] < e->nodes.data[n].nkids) {
                uint32_t k = kid(x->L, n, it[sp - 1]++);
                if (k != TN) {
                    q->pre[k] = c++;
                    q->stk[sp] = k;
                    it[sp++] = 0;
                }
            } else {
                q->end[n] = c - 1;
                sp--;
            }
        }
    }
    q->kn = xa(x, nn * sizeof *q->kn);
    for (p = 0; p < no; p++)
        if (x->kcell[ord[p]])
            q->kn[q->nkn++] = q->pre[ord[p]];
    qsort(q->kn, q->nkn, sizeof *q->kn, cmpu);
    q->ls = xa(x, (x->L->nreg + 1) * sizeof *q->ls);       /* the live loads per register */
    for (p = 0; p < no; p++)
        if ((r = loads_reg(x, ord[p])) && r <= x->L->nreg)
            q->ls[r]++;
    for (r = 0; r < x->L->nreg; r++)
        q->ls[r + 1] += q->ls[r];
    q->ll = xa(x, (q->ls[x->L->nreg] + 1) * sizeof *q->ll);
    fill = xa(x, (nk > x->L->nreg ? nk : x->L->nreg) * sizeof *fill);
    for (p = 0; p < no; p++)
        if ((r = loads_reg(x, ord[p])) && r <= x->L->nreg)
            q->ll[q->ls[r - 1] + fill[r - 1]++] = ord[p];
    q->ks = xa(x, (nk + 1) * sizeof *q->ks);
    for (p = 0; p < no; p++) {      /* count each key's positions, then fill them */
        uint32_t keys[2];
        int i, m = writer_keys(x, ord[p], nc, keys);
        size_t np = m ? positions(x, q, ord[p], buf) : 0;
        for (i = 0; i < m; i++)
            q->ks[keys[i] + 1] += (uint32_t)np;
    }
    for (a = 0; a < nk; a++)
        q->ks[a + 1] += q->ks[a];
    q->kp = xa(x, (q->ks[nk] + 1) * sizeof *q->kp);
    memset(fill, 0, nk * sizeof *fill);
    for (p = 0; p < no; p++) {
        uint32_t keys[2];
        int i, m = writer_keys(x, ord[p], nc, keys);
        size_t np = m ? positions(x, q, ord[p], buf) : 0;
        for (i = 0; i < m; i++)
            for (a = 0; a < np; a++)
                q->kp[q->ks[keys[i]] + fill[keys[i]]++] = q->pre[buf[a]];
    }
    for (a = 0; a < nk; a++)
        qsort(q->kp + q->ks[a], q->ks[a + 1] - q->ks[a], sizeof *q->kp, cmpu);
}

/* Over G: extends x->eff through register loads, so an initializer that only loads a register is evaluated when the roots that
 * fill it store or call (T3), numbers each noreturn call's kill cell (after the slots and field arrays: a cell it alone writes,
 * r2), and builds x->pq when the function has a call or an initializer list, the only operations whose siblings are
 * indeterminately sequenced.  Only the nodes the walk evaluates take part (x->live). */
void seq_mark(Ctx *x)
{
    El *e = x->L->e;
    size_t nc = x->sl.len + x->fa.len, nn = e->nodes.len, i, q, p, no = 0;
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
            x->kcell[n] = (uint32_t)nc++ + 1;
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
    for (p = 0; p < no; p++)
        if (e->nodes.data[ord[p]].op == TO_CALL || (e->nodes.data[ord[p]].op == TO_LOCAL && e->nodes.data[ord[p]].nkids > 1))
            break;
    if (nc && p < no)               /* else nothing is poisoned and no call can die */
        pq_build(x, ord, no, nc);
}

/* Whether key k has a position in [lo, hi]. */
static bool any(const struct Pq *q, size_t k, uint32_t lo, uint32_t hi)
{
    return in_range(q->kp + q->ks[k], q->ks[k + 1] - q->ks[k], lo, hi);
}

/* Whether a call in pre-order range [lo, hi] may write cell c: any field array (the state havocs them all after one, prove_call.c:
 * the callee may reach any allocation, not only through its arguments), and its own kill.  Never a slot.  A noreturn call and a
 * call that never runs (unseen) write nothing a sibling sees. */
static bool call_writes(Ctx *x, uint32_t lo, uint32_t hi, size_t c)
{
    const struct Pq *q = x->pq;
    if (c < x->sl.len)
        return false;
    return any(q, c < x->sl.len + x->fa.len ? q->nc : c, lo, hi);
}

/* Whether something in [lo, hi] may write cell c: a call, a store to c, or a store whose cell is unknown. */
static bool writes(Ctx *x, uint32_t lo, uint32_t hi, size_t c)
{
    const struct Pq *q = x->pq;
    return call_writes(x, lo, hi, c) || (c < x->sl.len + x->fa.len && (any(q, q->nc + 1, lo, hi) || any(q, c, lo, hi)));
}

/* Whether an indeterminately sequenced sibling of node n may write cell c (or run kill cell c).  Walks n's G-ancestors m; under
 * m's kid-parent p the other operands are the ranges either side of m's.  An initializer list's elements see each other's writes;
 * any other operation with two operands but a comma, which sequences them (taken as unsequenced: an extra mark only costs a proof) shows an operand its siblings'
 * calls' writes, and shows a call there everything its siblings write (its contract). */
bool seq_sib(Ctx *x, uint32_t n, size_t c)
{
    struct Pq *q = x->pq;
    bool call = nd(x->L, n)->op == TO_CALL;
    size_t sp = 0;
    q->ep++;
    visit(q, n, q->stk, &sp);
    while (sp) {
        uint32_t m = q->stk[--sp], p = q->par[m];
        if (p != TN) {
            uint32_t lo1 = q->pre[p] + 1, hi1 = q->pre[m] - 1, lo2 = q->end[m] + 1, hi2 = q->end[p];
            const TNode *t = nd(x->L, p);
            if (t->op == TO_LOCAL ? writes(x, lo1, hi1, c) || writes(x, lo2, hi2, c)
                : t->nkids > 1 && t->op != TO_COMMA && (call_writes(x, lo1, hi1, c) || call_writes(x, lo2, hi2, c) ||
                                   (call && (writes(x, lo1, hi1, c) || writes(x, lo2, hi2, c)))))
                return true;
            visit(q, p, q->stk, &sp);
        }
        up_loads(x, q, m, q->stk, &sp);
    }
    return false;
}

/* Whether store n never takes effect (unseen): ev_store then owes its goals and changes no state. */
bool seq_unseen(Ctx *x, uint32_t n)
{
    return x->pq && seqon(x) && x->live[n] && unseen(x, n);
}

/* Whether a call under node n may write cell c (or run kill cell c). */
bool seq_under(Ctx *x, uint32_t n, size_t c)
{
    return call_writes(x, x->pq->pre[n], x->pq->end[n], c);
}

/* Guard: refuses the function when node n is evaluated though seq_mark took it as dead and left it out of G. */
void seq_live(Ctx *x, uint32_t n)
{
    if (x->pq && seqon(x) && !x->live[n])
        unsup(x, "internal: node %u evaluated, which seq_mark took as dead", n);
}

/* cur, the value of cell c at node n, or a fresh one when a sibling of n may write c. */
PsT seq_pois(Ctx *x, uint32_t n, int c, PsT cur)
{
    if (!x->pq || !seqon(x) || c < 0)
        return cur;
    seq_live(x, n);
    if (!seq_sib(x, n, (size_t)c))
        return cur;
    return (size_t)c < x->sl.len ? ps_fresh(&x->ps, PS_BV, x->sl.data[c].w) : ps_fresh(&x->ps, PS_ARR, x->fa.data[(size_t)c - x->sl.len].w);
}

/* Call n's contract sees a fresh array for each field array a sibling may write, and a stale cell for each pointer cell one may
 * (a read of it refuses, as cell_read does in code: the contract would name the object before or after the sibling's store).  The
 * first call swaps them in, keeping the state's in keep (zeroed, one per slot and field array), and the second puts the state's back. */
void seq_hide(Ctx *x, St *s, uint32_t n, PsT *keep)
{
    size_t c, ns = x->sl.len;
    for (c = 0; c < ns + x->fa.len; c++) {
        PsT *v = c < ns ? &s->loc[c] : &s->mem[c - ns], f;
        if (c < ns && x->sl.data[c].kind != SK_CELL)
            continue;
        if (keep[c]) {
            *v = keep[c];
            keep[c] = 0;
        } else if ((c >= ns || *v) && (f = seq_pois(x, n, (int)c, *v)) != *v) {
            keep[c] = *v;
            *v = c < ns ? 0 : f;
        }
    }
}
