/* prove_walk.c - walks and printing over the prover's term DAG (prove_walk.h; the terms are prove_smt.h's). */
#include "prove_walk.h"

#include <stdio.h>
#include <string.h>

#include "hash.h"

/* ---- walks ---- */

void ps_set_free(PsSet *s) { free(s->k); free(s->n); }

/* t's number, a new one (0) if t is not in the set; the pointer holds until the next insertion */
uint32_t *ps_set_at(PsSet *s, PsT t)
{
    size_t h, i;
    if (s->cap)
        for (h = (size_t)hash64(&t, sizeof t, 0) & (s->cap - 1); s->k[h]; h = (h + 1) & (s->cap - 1))
            if (s->k[h] == t) return &s->n[h];
    if (2 * (s->len + 1) > s->cap) {
        PsSet g = { xcalloc(s->cap ? 2 * s->cap : 32, sizeof *g.k), NULL, s->cap ? 2 * s->cap : 32, s->len };
        g.n = xcalloc(g.cap, sizeof *g.n);
        for (i = 0; i < s->cap; i++)
            if (s->k[i]) {
                for (h = (size_t)hash64(&s->k[i], sizeof s->k[i], 0) & (g.cap - 1); g.k[h]; h = (h + 1) & (g.cap - 1)) {}
                g.k[h] = s->k[i]; g.n[h] = s->n[i];
            }
        ps_set_free(s);
        *s = g;
    }
    for (h = (size_t)hash64(&t, sizeof t, 0) & (s->cap - 1); s->k[h]; h = (h + 1) & (s->cap - 1)) {}
    s->k[h] = t;
    s->len++;
    return &s->n[h];
}

/* fn(u, node, t) on the first arrival at each node reachable from t, parents before children; false: leave its children out.
 * The set counts the arrivals, so after the walk it holds how many nodes of the walk use each node. */
void ps_walk(const Ps *ps, PsSet *seen, PsT t, bool (*fn)(void *, const PsNode *, PsT), void *u)
{
    const PsNode *n = ps_at(ps, t);
    if ((*ps_set_at(seen, t))++ || !fn(u, n, t)) return;
    if (n->a) ps_walk(ps, seen, n->a, fn, u);
    if (n->b) ps_walk(ps, seen, n->b, fn, u);
    if (n->c) ps_walk(ps, seen, n->c, fn, u);
}

typedef struct AnyCx { const Ps *ps; bool (*is)(const Ps *, const PsNode *, int); int arg; bool hit; } AnyCx;

static bool any_fn(void *u, const PsNode *n, PsT t)
{
    AnyCx *c = u;
    (void)t;
    c->hit |= c->is(c->ps, n, c->arg);
    return !c->hit;
}

/* Does a node of t, one the walk (seen) has not been to, satisfy is(ps, node, arg)? */
bool ps_any(const Ps *ps, PsSet *seen, PsT t, bool (*is)(const Ps *, const PsNode *, int), int arg)
{
    AnyCx c = { ps, is, arg, false };
    ps_walk(ps, seen, t, any_fn, &c);
    return c.hit;
}

static bool is_op(const Ps *ps, const PsNode *n, int op) { (void)ps; return n->op == op; }

bool ps_has(const Ps *ps, PsT t, int op)
{
    PsSet seen = {0};
    bool r = ps_any(ps, &seen, t, is_op, op);
    ps_set_free(&seen);
    return r;
}

/* ---- printing ---- */

static const char *const op_name[] = {
    [PS_BVADD] = "bvadd", [PS_BVMUL] = "bvmul", [PS_BVAND] = "bvand", [PS_BVOR] = "bvor", [PS_BVXOR] = "bvxor", [PS_BVSHL] = "bvshl", [PS_BVLSHR] = "bvlshr", [PS_BVASHR] = "bvashr", [PS_BVULT] = "bvult", [PS_BVULE] = "bvule",
    [PS_BVSUB] = "bvsub", [PS_BVSLT] = "bvslt", [PS_BVSLE] = "bvsle",
    [PS_BVUDIV] = "bvudiv", [PS_BVSDIV] = "bvsdiv", [PS_BVUREM] = "bvurem", [PS_BVSREM] = "bvsrem",
    [PS_IADD] = "+", [PS_IMUL] = "*", [PS_ISUB] = "-", [PS_ILT] = "<", [PS_ILE] = "<=",
    [PS_EQ] = "=", [PS_AND] = "and", [PS_OR] = "or", [PS_NOT] = "not", [PS_IMP] = "=>",
    [PS_SEL] = "select", [PS_STORE] = "store", [PS_ITE] = "ite"
};

void ps_put_sort(StrBuf *sb, int sort, unsigned w)
{
    switch (sort) {
    case PS_BOOL: sb_puts(sb, "Bool"); break;
    case PS_INT: sb_puts(sb, "Int"); break;
    case PS_BV: sb_printf(sb, "(_ BitVec %u)", w); break;
    case PS_ARR2: sb_printf(sb, "(Array (_ BitVec %u) (Array (_ BitVec 64) (_ BitVec %u)))", PS_SLOTW, w); break;
    default: sb_printf(sb, "(Array (_ BitVec 64) (_ BitVec %u))", w); break;
    }
}

/* One scope: a root, or a quantifier's body (it is printed on its own, since the bound variable fixes what may be bound outside it).
 * `use` counts, per node, the nodes of the scope that use it; a node used twice or more is let-bound (_s<node>), once, before its users. */
typedef struct PsPr { const Ps *ps; StrBuf *sb; PsSet use; } PsPr;

#define PR_DONE 0x80000000u            /* in a use count: the node's children are bound */

static void put(PsPr *p, PsT t, bool def);
static void scope(const Ps *ps, PsT t, StrBuf *sb);

static bool shared(PsPr *p, const PsNode *n, PsT t) { return n->a && (*ps_set_at(&p->use, t) & ~PR_DONE) >= 2; }

static bool inner(void *u, const PsNode *n, PsT t) { (void)u; (void)t; return n->op != PS_FORALL; }

/* The lets of the shared nodes under t, children first; how many are open */
static unsigned bind(PsPr *p, PsT t)
{
    const PsNode *n = ps_at(p->ps, t);
    uint32_t *c = ps_set_at(&p->use, t);
    unsigned open = 0;
    if (*c & PR_DONE) return 0;
    *c |= PR_DONE;
    if (n->op != PS_FORALL) {
        if (n->a) open += bind(p, n->a);
        if (n->b) open += bind(p, n->b);
        if (n->c) open += bind(p, n->c);
    }
    if (shared(p, n, t)) {
        sb_printf(p->sb, "(let ((_s%u ", t);
        put(p, t, true);
        sb_puts(p->sb, ")) ");
        open++;
    }
    return open;
}

static void scope(const Ps *ps, PsT t, StrBuf *sb)
{
    PsPr p = { ps, sb, {0} };
    unsigned open;
    ps_walk(ps, &p.use, t, inner, NULL);
    open = bind(&p, t);
    put(&p, t, false);
    while (open--) sb_putc(sb, ')');
    ps_set_free(&p.use);
}

void ps_print(const Ps *ps, PsT t, StrBuf *sb) { scope(ps, t, sb); }

/* t's text; a let-bound node prints as its name unless def asks for its definition */
static void put(PsPr *p, PsT t, bool def)
{
    const Ps *ps = p->ps;
    StrBuf *sb = p->sb;
    const PsNode *n = ps_at(ps, t);
    char fb[24];
    if (!def && shared(p, n, t)) { sb_printf(sb, "_s%u", t); return; }
    switch (n->op) {
    case PS_TRUE: sb_puts(sb, "true"); return;
    case PS_FALSE: sb_puts(sb, "false"); return;
    case PS_BVC: sb_printf(sb, "(_ bv%llu %u)", (unsigned long long)n->k, (unsigned)n->w); return;
    case PS_INTC: sb_printf(sb, "%llu", (unsigned long long)n->k); return;
    case PS_P64: sb_puts(sb, "18446744073709551616"); return;
    case PS_VAR: sb_puts(sb, ps_name(ps, n->k, fb)); return;
    case PS_FORALL:
        sb_puts(sb, "(forall ((");
        sb_puts(sb, ps_name(ps, ps_at(ps, n->a)->k, fb));
        sb_putc(sb, ' ');
        ps_put_sort(sb, ps_at(ps, n->a)->sort, ps_at(ps, n->a)->w);
        sb_puts(sb, ")) ");
        scope(ps, n->b, sb);
        sb_putc(sb, ')');
        return;
    case PS_B2I:                    /* not SMT-LIB: only the Int tier reads it (ps_valid answers `unknown`) */
        sb_puts(sb, n->k & PS_SIGNED ? "(b2i_s " : "(b2i_u ");
        put(p, n->a, false);
        sb_putc(sb, ')');
        return;
    case PS_RESIZE: {
        unsigned from = ps_at(ps, n->a)->w, to = (unsigned)(n->k & 0xff);
        if (to == from) { put(p, n->a, false); return; }
        if (to < from) sb_printf(sb, "((_ extract %u 0) ", to - 1);
        else sb_printf(sb, "((_ %s %u) ", n->k & PS_SIGNED ? "sign_extend" : "zero_extend", to - from);
        put(p, n->a, false);
        sb_putc(sb, ')');
        return;
    }
    default: break;
    }
    sb_putc(sb, '(');
    sb_puts(sb, op_name[n->op]);
    sb_putc(sb, ' ');
    put(p, n->a, false);
    if (n->b) { sb_putc(sb, ' '); put(p, n->b, false); }
    if (n->c) { sb_putc(sb, ' '); put(p, n->c, false); }
    sb_putc(sb, ')');
}

