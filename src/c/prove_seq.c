/* prove_seq.c - unsequenced accesses in --prove (C11 6.5p2) and the deferred end of a noreturn call's path (docs/PROVE_UNSEQ_PLAN.md
 * T1).  The evaluator logs each access of a state cell in Ctx.acc; an operation whose operands are unsequenced owes, for each pair
 * of accesses to one cell from two of its operands with a write among them, that they do not touch the same place. */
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
    vec_push(&x->acc, a);
    return (int)x->acc.len - 1;
}

static PsT and0(Ctx *x, PsT a, PsT b)
{
    return !a ? b : !b ? a : op2(x, PS_AND, a, b);
}

/* Entry i's guard as read on state s: 0 (true) when it ran on s itself, whose hypotheses it was logged under s still holds. */
static PsT guard(Ctx *x, St *s, size_t i)
{
    const Acc *a = &x->acc.data[i];
    return a->st == s ? 0 : and_all(x, a->st->hy.data, a->nhy);
}

/* The conflicts of one operation, as one disjunction (a check per pair would grow the path by one assumption each, and an
 * assignment chain `a = b = a = ... = j` owes as many pairs as the square of its length). */
typedef struct Owed { PsT any; bool top; } Owed;

/* Accesses i and j of one cell, unsequenced, one a write, meet when both run and, on a field array, at one index. */
static void owe(Ctx *x, St *s, Owed *o, size_t i, size_t j)
{
    const Acc *a = &x->acc.data[i], *b = &x->acc.data[j];
    PsT c = and0(x, and0(x, guard(x, s, i), guard(x, s, j)), a->idx && b->idx ? op2(x, PS_EQ, a->idx, b->idx) : 0);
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
            if (x->acc.data[p].cell == CELL_KILL)
                continue;
            for (k = j + 1; k < nops; k++)
                for (q = lo[k]; q < hi[k]; q++)
                    if (x->acc.data[q].cell == x->acc.data[p].cell && (x->acc.data[p].w || x->acc.data[q].w))
                        owe(x, s, &o, p, q);
            if (own >= 0 && x->acc.data[p].w && !x->acc.data[p].settled && x->acc.data[p].cell == x->acc.data[own].cell)
                owe(x, s, &o, (size_t)own, p);
        }
    if (o.top || o.any)
        check(x, s, loc, "unsequenced access", notq(x, o.top ? ps_true(&x->ps) : o.any));
}

/* The accesses from lo on are sequenced before what follows (a call's arguments, before its body and its value). */
void seq_settle(Ctx *x, uint32_t lo)
{
    size_t i;
    for (i = lo; i < x->acc.len; i++)
        x->acc.data[i].settled = true;
}

/* The end of a full expression whose evaluation logged from lo on: a noreturn call in it ends the path where it ran. */
void seq_kill(Ctx *x, St *s, uint32_t lo)
{
    Owed o = {0, false};
    size_t i;
    for (i = lo; i < x->acc.len && !o.top; i++)
        if (x->acc.data[i].cell == CELL_KILL) {
            PsT g = guard(x, s, i);
            if (!g)
                o.top = true;
            else
                o.any = o.any ? op2(x, PS_OR, o.any, g) : g;
        }
    if (o.top || o.any)
        push_hy(s, notq(x, o.top ? ps_true(&x->ps) : o.any));
}
