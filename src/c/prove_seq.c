/* prove_seq.c - unsequenced accesses in --prove (C11 6.5p2) and the end of a noreturn call's path (docs/PROVE_UNSEQ_PLAN.md T1, r2).
 * The evaluator logs each access of a state cell in Ctx.acc; an operation whose operands are unsequenced owes, for each pair of
 * accesses to one cell from two of its operands with a write among them, that they do not touch the same place.  A noreturn call
 * waits in Ctx.kills: it excuses the goals of what is sequenced after it, and ends its path at the full expression's end. */
#include "c/prove_int.h"

/* Logging is on for code only: a contract's stub tree (pool, args) and a spec have foreign or no accesses. */
bool seqon(Ctx *x)
{
    return !x->inspec && !x->args && !x->pool;
}

/* Logs one access on s's path; its index in the arena, or -1 when logging is off. */
int logacc(Ctx *x, St *s, int cell, PsT idx, bool w)
{
    Acc a;
    if (!seqon(x))
        return -1;
    a.cell = cell;
    a.idx = idx;
    a.st = s;
    a.nhy = (uint32_t)s->hy.len;
    a.w = w;
    a.settled = false;
    a.rgn = x->cur;
    a.blk = x->curblk;
    a.orig = (uint32_t)x->acc.len;
    vec_push(&x->acc, a);
    return (int)x->acc.len - 1;
}

static PsT and0(Ctx *x, PsT a, PsT b)
{
    return !a ? b : !b ? a : op2(x, PS_AND, a, b);
}

/* Entry a's guard as read on state s: 0 (true) when it ran on s itself, whose hypotheses it was logged under s still holds. */
static PsT guard(St *s, Ctx *x, const Acc *a)
{
    return a->st == s ? 0 : and_all(x, a->st->hy.data, a->nhy);
}

/* The conflicts of one operation, as one disjunction (a check per pair would grow the path by one assumption each, and an
 * assignment chain `a = b = a = ... = j` owes as many pairs as the square of its length). */
typedef struct Owed { PsT any; bool top; } Owed;

/* Accesses i and j of one cell, unsequenced, one a write, meet when both run and, on a field array, at one index.  Two copies of
 * one access (a register loaded twice) are one access. */
static void owe(Ctx *x, St *s, Owed *o, size_t i, size_t j)
{
    const Acc *a = &x->acc.data[i], *b = &x->acc.data[j];
    PsT c;
    if (a->orig == b->orig)
        return;
    c = and0(x, and0(x, guard(s, x, a), guard(s, x, b)), a->idx && b->idx ? op2(x, PS_EQ, a->idx, b->idx) : 0);
    if (!c)
        o->top = true;
    else if (!o->top)
        o->any = o->any ? op2(x, PS_OR, o->any, c) : c;
}

/* The operands [lo[j], hi[j]) of one operation are unsequenced: a pair from two of them conflicts when one writes.  own, the
 * operation's own access (a store's write, a load's read) or -1, follows its operands' value computations (6.5.16p3) but not their
 * side effects, so it conflicts with each unsettled write in them.  The operation owes that no conflict meets. */
void seq_check(Ctx *x, St *s, SrcLoc loc, const uint32_t *lo, const uint32_t *hi, unsigned nops, int own)
{
    unsigned j, k;
    uint32_t p, q;
    bool wr = false;
    Owed o = {0, false};
    if (!seqon(x))
        return;
    for (j = 0; j < nops && !wr; j++)          /* no write among the operands: nothing can pair (the common case) */
        for (p = lo[j]; p < hi[j] && !wr; p++)
            wr = x->acc.data[p].w;
    if (!wr)
        return;
    for (j = 0; j < nops; j++)
        for (p = lo[j]; p < hi[j]; p++) {
            for (k = j + 1; k < nops; k++)
                for (q = lo[k]; q < hi[k]; q++)
                    if (x->acc.data[q].cell == x->acc.data[p].cell && (x->acc.data[p].w || x->acc.data[q].w))
                        owe(x, s, &o, p, q);
            if (own >= 0 && x->acc.data[p].w && !x->acc.data[p].settled && x->acc.data[p].cell == x->acc.data[own].cell)
                owe(x, s, &o, (size_t)own, p);
        }
    if (o.top || o.any)
        check_at(x, s, loc, "unsequenced access", notq(x, o.top ? ps_true(&x->ps) : o.any), true);
}

/* The accesses from lo on are sequenced before what follows (a call's arguments, before its body and its value). */
void seq_settle(Ctx *x, uint32_t lo)
{
    size_t i;
    for (i = lo; i < x->acc.len; i++)
        x->acc.data[i].settled = true;
}

static void seq_kill(Ctx *x, St *s);

/* Whether a and b are copies of one access logged alike (settled aside). */
static bool same_acc(const Acc *a, const Acc *b)
{
    return a->orig == b->orig && a->cell == b->cell && a->idx == b->idx && a->st == b->st && a->nhy == b->nhy && a->rgn == b->rgn &&
           a->blk == b->blk && a->w == b->w;
}

/* Root (a statement or a terminator's value) was evaluated, logging from lo on.  A root the lowering made to fill register r keeps
 * its accesses for the loads of r (replacing what it logged on an earlier walk), settled when a sequence point follows it; any
 * other root ends a full expression (seq_kill). */
void seq_end(Ctx *x, St *s, uint32_t root, uint32_t lo)
{
    bool sq;
    uint32_t r = cfg_root_reg(x->L, root, &sq), i, j, k;
    U32Vec *v;
    if (!r || !x->racc) {
        seq_kill(x, s);
        return;
    }
    v = &x->racc[r - 1];
    if (x->rwalked[root]) {         /* only a root walked again (a loop) has pairs to replace: the scan stays off the common path */
        for (i = k = 0; i < v->len; i += 2)
            if (v->data[i] != root) {
                v->data[k++] = v->data[i];
                v->data[k++] = v->data[i + 1];
            }
        v->len = k;
    }
    k = (uint32_t)v->len;
    x->rwalked[root] = 1;
    for (i = lo; i < x->acc.len; i++) {
        Acc *a = &x->acc.data[i];
        if (sq)
            a->settled = true;
        for (j = k; j < v->len && !same_acc(&x->acc.data[v->data[j + 1]], a); j += 2)
            ;
        if (j < v->len) {           /* a second copy of one access (a register loaded twice, as a GNU ?: does): kept once, or the
                                     * slice doubles at each nesting level */
            x->acc.data[v->data[j + 1]].settled &= a->settled;
            continue;
        }
        vec_push(v, root);
        vec_push(v, i);
    }
}

/* Whether entry a was logged where its guard and index mean nothing at the current block: another region, or a loop body the
 * current block is outside (the entry's terms may name an iteration's values). */
static bool foreign(Ctx *x, const Acc *a)
{
    uint32_t c;
    if (a->rgn != x->cur)
        return true;
    for (c = 0; c < x->nblk; c++)
        if (x->cut[c] && x->body[c * x->nblk + a->blk] && !x->body[c * x->nblk + x->curblk])
            return true;
    return false;
}

/* A load of register r: the accesses of the roots that fill it join the current operand, as copies (orig kept).  A foreign copy is
 * wild, as if logged here with no guard or index (it meets every access of its cell). */
void seq_replay(Ctx *x, St *s, uint32_t r)
{
    U32Vec *v;
    size_t i, n;
    if (!x->racc || !seqon(x) || r >= x->L->nreg)
        return;
    v = &x->racc[r];
    n = v->len;
    for (i = 1; i < n; i += 2) {
        Acc a = x->acc.data[v->data[i]];
        if (foreign(x, &a)) {
            a.st = s;
            a.nhy = (uint32_t)s->hy.len;
            a.idx = 0;
            a.rgn = x->cur;
            a.blk = x->curblk;
        }
        vec_push(&x->acc, a);
    }
}

/* Noreturn call n ran on s: its kill waits in x->kills, under its guard, until the full expression ends (seq_kill). */
void seq_die(Ctx *x, St *s, uint32_t n)
{
    Acc a;
    if (!seqon(x)) {                /* a contract's stub tree: the path ends here */
        push_hy(s, notq(x, ps_true(&x->ps)));
        return;
    }
    if (!x->kcell || !x->kcell[n])
        unsup(x, "internal: a noreturn call at node %u that seq_mark did not number", n);
    a.cell = (int)x->kcell[n] - 1;
    a.idx = 0;
    a.st = s;
    a.nhy = (uint32_t)s->hy.len;
    a.w = a.settled = false;
    a.rgn = x->cur;
    a.blk = x->curblk;
    a.orig = (uint32_t)x->kills.len;
    vec_push(&x->kills, a);
}

/* The paths a waiting kill ends, as one disjunction of their guards (0: none): every kill but a foreign one (its guard means nothing
 * here, as for an access) and those whose cell is in u or d. */
static PsT dead(Ctx *x, St *s, const uint64_t *u, const uint64_t *d)
{
    PsT any = 0;
    size_t i;
    for (i = 0; i < x->kills.len; i++) {
        const Acc *a = &x->kills.data[i];
        size_t c = (size_t)a->cell;
        PsT g;
        if (foreign(x, a) || (u && (u[c / 64] >> (c % 64) & 1)) || (d && (d[c / 64] >> (c % 64) & 1)))
            continue;
        if (!(g = guard(s, x, a)))
            return ps_true(&x->ps);
        any = any ? op2(x, PS_OR, any, g) : g;
    }
    return any;
}

/* The paths on which a goal at node n is moot (0: none): those a waiting kill ends, unless it may run after n (a sibling may run it:
 * its cell is in n's sibling set) or, for a goal that orders n's operands' accesses (opord), it is under n (it may run after one of
 * them).  Any other waiting kill is sequenced before n, whose operands are computed before it and whose value it never gets. */
PsT seq_dead(Ctx *x, St *s, uint32_t n, bool opord)
{
    if (!x->kills.len || n == TN || !x->pois || !seqon(x))     /* a contract's tree: n is not this function's node */
        return 0;
    if (!x->live[n])                /* guard: seq_mark left this node's sibling set empty, which would excuse too much */
        unsup(x, "internal: a goal at node %u, which seq_mark took as dead", n);
    return dead(x, s, x->pois + (size_t)n * x->pnw, opord ? x->pcw + (size_t)n * x->pnw : NULL);
}

/* The end of a full expression: each waiting kill ends the path where it ran.  It applies every waiting kill, so it relies on the
 * lowering tagging every root that runs inside a full expression with its register (cfg_root_reg): an untagged root mid-expression
 * would end a sibling's path before the sibling is checked. */
static void seq_kill(Ctx *x, St *s)
{
    PsT t = x->kills.len ? dead(x, s, NULL, NULL) : 0;
    if (t)
        push_hy(s, notq(x, t));
    x->kills.len = 0;
}
