/* prove_run.c - the driver of --prove: one function's Cfg and its #pragma cereal specs become solver goals
 * (prove_smt.h) and a per-obligation report.
 *
 * Execution is symbolic and forward over the placed blocks.  A cut point is the target of a retreating edge
 * (design decision e3); the code after it is a region analysed from the merge of the states that reach it, with the cells its
 * loop stores freed, under the requires and the invariants of that cut point (docs/PROVE_LOOP_ENTRY_PLAN.md).  Reaching a cut
 * point ends a path and yields that point's invariant goals. */
#include "c/prove_int.h"
#include "c/prove_memo.h"

/* ---- the graph ---- */

static unsigned succs(Ctx *x, uint32_t b, uint32_t out[2])
{
    const CBlk *B = &x->L->b.data[b];
    switch (B->term) {
    case TK_JMP: out[0] = B->a; return 1;
    case TK_BR: out[0] = B->a; out[1] = B->b; return 2;
    case TK_RET: return 0;
    default: unsup(x, "a switch, computed goto or open block"); return 0;
    }
}

/* Cut points (targets of retreating edges) and each one's natural loop. */
static void find_loops(Ctx *x)
{
    Cfg *L = x->L;
    size_t pos, i, j;
    VEC(uint32_t) es = {0}, et = {0};
    for (pos = 0; pos < L->npl; pos++) {         /* before any vector is live: succs may give up */
        uint32_t t[2];
        succs(x, x->ord[pos], t);
    }
    for (pos = 0; pos < L->npl; pos++) {
        uint32_t b = x->ord[pos], t[2];
        unsigned k = succs(x, b, t), q;
        for (q = 0; q < k; q++) {
            vec_push(&es, b);
            vec_push(&et, t[q]);
        }
    }
    x->nblk = (uint32_t)L->b.len;
    x->cut = xa(x, x->nblk);
    x->queued = xa(x, x->nblk);
    x->body = xa(x, (size_t)x->nblk * x->nblk);
    for (i = 0; i < es.len; i++)
        if (L->b.data[et.data[i]].pos <= L->b.data[es.data[i]].pos)
            x->cut[et.data[i]] = 1;
    for (j = 0; j < x->nblk; j++) {
        uint8_t *in = x->body + j * x->nblk;
        VEC(uint32_t) stack = {0};
        if (!x->cut[j])
            continue;
        in[j] = 1;
        for (i = 0; i < es.len; i++)
            if (et.data[i] == j && L->b.data[es.data[i]].pos >= L->b.data[j].pos && !in[es.data[i]]) {
                in[es.data[i]] = 1;
                vec_push(&stack, es.data[i]);
            }
        while (stack.len) {
            uint32_t m = stack.data[--stack.len];
            for (i = 0; i < es.len; i++)
                if (et.data[i] == m && !in[es.data[i]]) {
                    in[es.data[i]] = 1;
                    vec_push(&stack, es.data[i]);
                }
        }
        vec_free(&stack);
        if (in[x->ord[0]] && x->ord[0] != j) {
            vec_free(&es);
            vec_free(&et);
            unsup(x, "a loop with more than one entry");
        }
    }
    vec_free(&es);
    vec_free(&et);
}

static size_t body_size(Ctx *x, uint32_t c)
{
    size_t n = 0, i;
    for (i = 0; i < x->nblk; i++)
        n += x->body[(size_t)c * x->nblk + i];
    return n;
}

/* A function with no specs of its own inherits the contract of its prototype, evaluated in the prototype's pool (T6). */
static void inherit(Ctx *x)
{
    const El *e = x->L->e;
    const Contract *k = sum_find(x->c, e->fsym);
    size_t i;
    if (!k || !k->proto)
        return;
    for (i = 0; i < e->nodes.len; i++)
        if (e->nodes.data[i].op == TO_SPEC && (e->nodes.data[i].val == SPEC_REQUIRES || e->nodes.data[i].val == SPEC_ENSURES))
            return;
    if (k->unlowerable)
        unsup(x, "a prototype's contract that does not lower");
    x->inh = k;
    tast_psym(e, &x->psym);
}

/* Sorts the specs: requires and ensures lead the entry block, an invariant belongs to its innermost loop. */
static void collect_specs(Ctx *x)
{
    Cfg *L = x->L;
    size_t pos, i;
    for (pos = 0; pos < L->npl; pos++) {
        uint32_t b = x->ord[pos];
        const CBlk *B = &L->b.data[b];
        for (i = 0; i < B->st.len; i++) {
            uint32_t n = B->st.data[i];
            int kind;
            if (nd(L, n)->op != TO_SPEC)
                continue;
            kind = (int)nd(L, n)->val;
            if (kind == SPEC_INVARIANT) {
                SpecAt sa;
                uint32_t c, best = TN;
                for (c = 0; c < x->nblk; c++)
                    if (x->cut[c] && x->body[(size_t)c * x->nblk + b] && (best == TN || body_size(x, c) < body_size(x, best)))
                        best = c;
                if (best == TN)
                    unsup(x, "an invariant outside a loop");
                sa.cut = best; sa.node = n;
                vec_push(&x->inv, sa);
            } else if ((kind == SPEC_REQUIRES || kind == SPEC_ENSURES) && pos == 0) {
                vec_push(kind == SPEC_REQUIRES ? &x->req : &x->ens, n);
            } else {
                unsup(x, "a contract that is not at the start of the function");
            }
        }
    }
    if (x->inh) {
        for (i = 0; i < x->inh->req.len; i++)
            vec_push(&x->req, x->inh->req.data[i]);
        for (i = 0; i < x->inh->ens.len; i++)
            vec_push(&x->ens, x->inh->ens.data[i]);
    }
}

/* The term of the spec expression at node expr (of the function's own tree, or of the pool of k, the contract it inherits). */
PsT spec_expr_term(Ctx *x, St *s, uint32_t expr, const Contract *k)
{
    Cfg *L = x->L;
    PsT r;
    if (k) {
        x->L = (Cfg *)&k->stub;
        x->pool = k;
    }
    x->inspec = true;
    r = cnd(x, s, ev(x, s, expr));
    x->inspec = false;
    x->L = L;
    x->pool = NULL;
    x->args = NULL;
    return r;
}

/* The term of spec (a TO_SPEC of the function's own tree, or of the pool of k): its expression's. */
PsT spec_term(Ctx *x, St *s, uint32_t spec, const Contract *k)
{
    return spec_expr_term(x, s, kid(k ? (Cfg *)&k->stub : x->L, spec, 0), k);
}

/* The location of a spec node (of the same tree as spec_term reads). */
static SrcLoc spec_loc(Ctx *x, uint32_t spec, const Contract *k)
{
    return nd(k ? (Cfg *)&k->stub : x->L, spec)->loc;
}

/* A value n outside the subset whose value is dropped (the initializer of a floating or unbound pointer local, or an element; no
 * slot holds it, and reading such an object refuses): the goals of what computing it evaluates.  Its integer operands are
 * evaluated (their goals owed, the operands of one operation checked for unsequenced accesses as ev2 does), and so is a call,
 * store or post-increment, as ev does; a read through memory refuses, since its goal is outside the subset, and so does an
 * operation not listed.  Code's && || ?: are lowered to branches, so every kid here is evaluated (r1 review #3). */
static void ev_drop(Ctx *x, St *s, uint32_t n)
{
    Cfg *L = x->L;
    const TNode *t = nd(L, n);
    uint32_t j, lo[4], hi[4];
    unsigned w;
    bool sg;
    if ((int_ty(x, t->ty, &w, &sg) && t->op != TO_DEREF && t->op != TO_FIELD && t->op != TO_SYM) ||     /* an lvalue (`&b[i]`) is walked */
        t->op == TO_CALL || t->op == TO_STORE || t->op == TO_POST) {
        ev(x, s, n);
        return;
    }
    switch (t->op) {
    case TO_LOAD:               /* a local's or a register's value owes nothing */
        if (nd(L, kid(L, n, 0))->op != TO_SYM && nd(L, kid(L, n, 0))->op != TO_TMP && nd(L, kid(L, n, 0))->op != TO_REG)
            unsup(x, "a read through memory of a value outside the subset");
        return;
    case TO_FCONST: case TO_CONST: case TO_SYM: case TO_TMP: case TO_REG: case TO_STR:
        return;
    case TO_CAST: case TO_UNOP: case TO_BINOP: case TO_COMMA: case TO_PTRADD: case TO_ADDR: case TO_DEREF: case TO_FIELD:
        break;
    default:
        unsup(x, "the %s operation in a value outside the subset", opn[t->op]);
        return;
    }
    if (t->nkids > 4) {
        unsup(x, "the %s operation with %u operands", opn[t->op], t->nkids);
        return;
    }
    for (j = 0; j < t->nkids; j++) {
        lo[j] = ACCN(x);
        ev_drop(x, s, kid(L, n, j));
        hi[j] = ACCN(x);
    }
    if (t->nkids > 1 && t->op != TO_COMMA)
        seq_check(x, s, t->loc, lo, hi, t->nkids, -1);
}

/* Does a value of type ty hold a pointer: is it one, or an array or record with one at any depth? */
static bool holds_ptr(Ctx *x, TypeId ty)
{
    TypeTable *tt = &x->c->tt;
    if (is_ptr(x->c, ty))
        return true;
    if (tkind(x->c, ty) == TY_ARRAY)
        return holds_ptr(x, type_base(tt, type_canon(tt, ty)));
    if (type_is_record(tt, ty)) {
        const Record *r = type_record(tt, ty);
        uint32_t i;
        for (i = 0; i < r->nfields; i++)
            if (holds_ptr(x, tt->fields.data[r->fields + i].ty))
                return true;
    }
    return false;
}

/* The initialiser of a struct or array local: `elem +off value` kids (a `load` of another object or a `str` stand alone), whether or
 * not the local is read.  An integer value is evaluated, its goals owed, and discarded (the object's contents stay free); a
 * floating or pointer one is evaluated for its goals (ev_drop); an aggregate one is skipped, or refused when it has a call, a
 * store or a read through a pointer (a goal it would owe).  The kids run in any
 * order (6.7.9p23): what one may write is poisoned in the others (prove_pois.c).
 * An element that puts a pointer into the object refuses (a pointer that is not a constant, or an aggregate that holds one): its
 * value is dropped, so the field would read as an object of its own, apart from the one stored (docs/PROVE_POINTEE_C1_PLAN.md, W6). */
static void init_kids(Ctx *x, St *s, uint32_t n)
{
    Cfg *L = x->L;
    uint32_t j;
    unsigned w;
    bool sg;
    for (j = 0; j < nd(L, n)->nkids; j++) {
        uint32_t k = kid(L, n, j), v = nd(L, k)->op == TO_ELEM ? kid(L, k, 0) : k, cv = v;
        while (nd(L, cv)->op == TO_CAST)
            cv = kid(L, cv, 0);
        if (is_ptr(x->c, nd(L, v)->ty) ? nd(L, cv)->op != TO_CONST : holds_ptr(x, nd(L, v)->ty))
            unsup(x, "a pointer put into a local object by its initializer");
        if (int_ty(x, nd(L, v)->ty, &w, &sg))
            ev(x, s, v);
        else if (!type_is_record(&x->c->tt, nd(L, v)->ty) && tkind(x->c, nd(L, v)->ty) != TY_ARRAY)
            ev_drop(x, s, v);
        else if (effects(x, v))
            unsup(x, "a call, store or read through a pointer in an initializer element that is not an integer");
    }
}

static void arrive(Ctx *x, St *s, uint32_t t, uint32_t from);
static void do_stmt(Ctx *x, St *s, uint32_t n)
{
    Cfg *L = x->L;
    uint32_t a0 = ACCN(x);          /* the statement's accesses (seq_end: a noreturn call in a full expression ends the path at its end) */
    switch (nd(L, n)->op) {
    case TO_EXPRSTMT:
        ev(x, s, kid(L, n, 0));
        break;
    case TO_LOCAL: {            /* `T x = e;` stores e; a declaration alone leaves x free */
        int sl, al, pi;
        unsigned iw;
        bool isg;
        if (type_is_record(&x->c->tt, nd(L, n)->ty) || tkind(x->c, nd(L, n)->ty) == TY_ARRAY) {
            init_kids(x, s, n);
            break;
        }
        sl = slot_of(x, nd(L, n)->sym, false);
        pi = pslot_of(x, nd(L, n)->sym, false);
        al = pi >= 0 ? -1 : alloc_of_sym(x, nd(L, n)->sym);
        if (nd(L, n)->nkids == 1 && sl < 0 && al < 0 && pi < 0 && !int_ty(x, nd(L, kid(L, n, 0))->ty, &iw, &isg)) {     /* no slot holds the value (floating, or an unbound pointer): its goals only */
            ev_drop(x, s, kid(L, n, 0));
            break;
        }
        if (nd(L, n)->nkids == 1) {     /* evaluated for its goals, calls and stores even when nothing reads x (an integer initialiser owes its goals); a bound pointer local's initialiser owes its goals here */
            Val v;
            v = ev(x, s, kid(L, n, 0));
            if (pi >= 0) {                  /* a pointer entry: the initialiser is a pointer into its allocation, at any offset */
                if (v.k != V_PTR || v.al != x->sl.data[pi].al)
                    unsup(x, "a pointer local whose initializer is not its allocation");
                s->loc[pi] = v.t;
                break;
            }
            if (al >= 0 && (v.k != V_PTR || v.al != al || !is_const0(x, v.t)))        /* the initialiser evaluates to the local's allocation at offset 0 (checked, not trusted) */
                unsup(x, "a pointer local whose initializer is not its allocation");
            if (sl >= 0) {
                v = bv(x, v);
                if (v.w != x->sl.data[sl].w)
                    unsup(x, "an initializer of another width");
                s->loc[sl] = v.t;
            }
        }
        break;
    }
    case TO_SPEC: case TO_NOP: break;
    default: unsup(x, "the statement %s", opn[nd(L, n)->op]);
    }
    seq_end(x, s, n, a0);       /* an initializer list once: its elements are siblings (6.7.9p23) */
}

static void do_term(Ctx *x, St *s, uint32_t b)
{
    Cfg *L = x->L;
    const CBlk *B = &L->b.data[b];
    uint32_t a0 = ACCN(x);          /* as do_stmt: the condition or return value is a full expression */
    switch (B->term) {
    case TK_JMP: arrive(x, s, B->a, b); break;
    case TK_BR: {
        Val v = ev(x, s, B->val);
        PsT c;
        St *s2;
        seq_end(x, s, B->val, a0);
        c = cnd(x, s, v);
        s2 = st_copy(x, s);
        push_hy(s, c);
        push_hy(s2, notq(x, c));
        arrive(x, s, B->a, b);
        arrive(x, s2, B->b, b);
        break;
    }
    case TK_RET: {
        size_t k;
        x->ret = mkv(V_BV, 0, 0, false);
        if (B->val != TN)
            x->ret = ev(x, s, B->val);
        seq_end(x, s, B->val, a0);
        if (x->ret.k == V_PTR && under_obj(x, x->ret.al))
            unsup(x, "the address of a local");
        for (k = 0; k < x->sl.len; k++)     /* an ensures reads a parameter's entry value; the state is dead after the return */
            if (x->sl.data[k].param)
                s->loc[k] = x->cell[k].entry;
        for (k = 0; k < x->ens.len; k++)
            add_goal(x, s, spec_loc(x, x->ens.data[k], x->inh), "ensures", spec_term(x, s, x->ens.data[k], x->inh));
        break;
    }
    default: unsup(x, "a switch, computed goto or open block");
    }
}

/* Runs f; a refusal inside it is noted and ends only that step, so the run goes on and lists every refusal it can reach (the
 * function is unsupported at the end and no goal is proved).  A refused statement is skipped and a refused terminator ends
 * its path: what lies past a refused branch condition is not seen. */
static void guard(Ctx *x, void (*f)(Ctx *, St *, uint32_t), St *s, uint32_t n)
{
    jmp_buf save;
    Cfg *L = x->L;
    memcpy(&save, &x->jb, sizeof save);
    if (setjmp(x->jb)) {
        x->L = L;                  /* a refusal inside a retained spec leaves its pool */
        x->pool = NULL;
        x->args = NULL;
        x->atens = false;
        x->inspec = false;
        x->gnode = TN;
        x->kills.len = 0;           /* the refused statement's kills excuse nothing after it */
        note(x, "%s", x->why);
    } else {
        f(x, s, n);
    }
    memcpy(&x->jb, &save, sizeof save);
}

static void mark_tree(Ctx *x, uint8_t *in, uint32_t n)
{
    uint32_t j;
    if (n == TN || in[n])
        return;
    in[n] = 1;
    for (j = 0; j < nd(x->L, n)->nkids; j++)
        mark_tree(x, in, kid(x->L, n, j));
}

/* Marks in the nodes the walk evaluates in block b: its statements' trees and its terminator's value (do_stmt, do_term). */
void mark_block(Ctx *x, uint8_t *in, uint32_t b)
{
    const CBlk *B = &x->L->b.data[b];
    size_t k;
    for (k = 0; k < B->st.len; k++)
        mark_tree(x, in, B->st.data[k]);
    if (B->term != TK_NONE && B->term != TK_JMP)
        mark_tree(x, in, B->val);
}

/* Whether a declaration of local object a (its `T x = ...;`) is among the nodes in. */
static bool obj_in(Ctx *x, const uint8_t *in, int a)
{
    uint32_t n;
    for (n = 0; n < x->L->e->nodes.len; n++)
        if (in[n] && nd(x->L, n)->op == TO_LOCAL && nd(x->L, n)->sym == x->al.data[a].sym)
            return true;
    return false;
}

/* A loop region starts at its head with a fresh offset per pointer entry, under the same allocation.  An allocation that a node makes
 * anew each time it runs (a call result keyed by its call node, an element of an array of pointers keyed by its load, a local object by
 * its declaration, or a path under any of them: p1 probe round 3, `obj_carry`) has one length across its instances, so an entry carried round the back edge may hold an earlier instance
 * that the region's hypotheses would confuse with the new one, and two entries carried in may hold two instances (one length, one
 * nullness).  Such an entry starts stale (no term): a read refuses (ptr_entry), a write clears it, a join keeps it (merge).  The nodes
 * that can have run more than once before a head, or run again between two of its entries, are those of loop bodies: its own loop's,
 * each enclosing loop's (an inner head is entered again on every outer iteration; `outer_after`), and an earlier loop's (q the first
 * instance, p the last; `sibling_null`, tests/prove/ptrloc_renew.c).  A node outside every loop runs at most once, so every entry over
 * its allocation holds the one instance (docs/PROVE_POINTEE_PLAN.md, "Once per region"). */
static void stale_carried(Ctx *x, St *s)
{
    uint8_t *in = NULL;
    size_t i, b;
    for (i = 0; i < x->sl.len; i++) {
        int a;
        if (x->sl.data[i].kind != SK_PTR && x->sl.data[i].kind != SK_PREG)
            continue;
        if (!in) {          /* the nodes of every loop body */
            size_t c;
            in = xa(x, x->L->e->nodes.len);
            for (c = 0; c < x->nblk; c++) {
                if (!x->cut[c])
                    continue;
                for (b = 0; b < x->nblk; b++)
                    if (x->body[c * x->nblk + b])
                        mark_block(x, in, (uint32_t)b);
            }
        }
        for (a = x->sl.data[i].al; a >= 0; a = x->al.data[a].parent) {
            int p = x->al.data[a].parent;
            uint32_t mk = x->al.data[a].poff;
            if (p == PAR_LOCAL || (p >= 0 && ptr_elems(x, p)) ? mk < x->L->e->nodes.len && in[mk] : p == PAR_OBJ && x->al.data[a].sym != SYM_NONE && obj_in(x, in, a)) {
                s->loc[i] = 0;
                break;
            }
        }
    }
}

/* The nodes the blocks of head t's loop evaluate. */
static uint8_t *loop_nodes(Ctx *x, uint32_t t)
{
    uint8_t *in = xa(x, x->L->e->nodes.len);
    size_t b;
    for (b = 0; b < x->nblk; b++)
        if (x->body[(size_t)t * x->nblk + b])
            mark_block(x, in, (uint32_t)b);
    return in;
}

/* How a loop's nodes in (loop_nodes) leave each cell (st_cells order) at its head (E4).  Kept (0): the cell holds its arrival value.
 * LS_FRESH: a store (registers included), a declaration's slots, a fresh store's length slots, or, for every field array, a call.
 * LS_STALE: a pointer cell stored by a store that is not a fresh store (it may name another allocation, which a variable cannot say);
 * LS_HARD (with LS_FRESH): a call or a store of unknown target, so no frame can describe the cell's change;
 * the levels a cell is given combine as bits. */
enum { LS_FRESH = 1, LS_STALE = 2, LS_HARD = 4 };

/* Whether cell i is a field array the loop only stores (no call, no unknown target), so it may keep a frame (E7). */
static bool frame_cand(const Ctx *x, const uint8_t *st, size_t i)
{
    return i >= x->sl.len && st[i] == LS_FRESH;
}

static const uint8_t *loop_stores(Ctx *x, const uint8_t *in)
{
    const El *e = x->L->e;
    size_t n = st_cells(x), j;
    uint8_t *st = xa(x, n);
    uint32_t i;
    for (i = 0; i < e->nodes.len; i++) {
        const TNode *nn = &e->nodes.data[i];
        if (!in[i])
            continue;
        if (nn->op == TO_CALL) {
            for (j = 0; j < x->fa.len; j++)
                st[x->sl.len + j] |= LS_FRESH | LS_HARD;
        } else if (nn->op == TO_STORE) {
            int k = store_cell(x, e->kids.data[nn->kid0]), p = fresh_store(x, i);
            if (k < 0)                      /* an unknown target: any cell */
                for (j = 0; j < n; j++)
                    st[j] |= LS_FRESH | LS_HARD;
            else
                st[k] |= (size_t)k < x->sl.len && x->sl.data[k].kind == SK_CELL && p < 0 ? LS_STALE : LS_FRESH;
            for (j = 0; p >= 0 && j < x->sl.len; j++)
                if (x->sl.data[j].kind == SK_LEN && x->sl.data[j].al == p)
                    st[j] |= LS_FRESH;
        } else if (nn->op == TO_LOCAL) {
            int k = slot_of(x, nn->sym, false), pi = pslot_of(x, nn->sym, false);
            if (k >= 0)
                st[k] |= LS_FRESH;
            if (pi >= 0)
                st[pi] |= LS_FRESH;
        }
    }
    return st;
}

/* The state head t's region (number r) starts from: the merge of the head's forward arrivals, each with a selector (a fresh Bool
 * hypothesis) when there are several, so two arrivals from different regions never alias: their variables are disjoint, and without
 * selectors merge's ite chain would pick the first whose path condition is satisfiable.  Then every cell the loop stores is free:
 * fresh, or for a pointer cell stale (E3, E4); except a field array whose every store writes an address the same at every iteration,
 * which holds the arrival memory with those addresses fresh (frame_mem). */
static St *region_start(Ctx *x, uint32_t t, unsigned r, const uint8_t *in, const uint8_t *st)
{
    St *list = NULL, *s, *q;
    HeadRef *h = &x->ref[t];
    size_t i, wm;
    if (!x->arr[t])
        unsup(x, "a loop head no forward arrival reached");
    for (q = x->arr[t]; q; q = q->next) {
        St *c = st_copy(x, q);
        if (x->arr[t]->next)
            push_hy(c, ps_fresh(&x->ps, PS_BOOL, 0));
        c->next = list;
        list = c;
    }
    s = st_copy(x, merge(x, list));
    aroot_all(x);
    wm = x->ps.v.len;
    h->fr = xa(x, st_cells(x) * sizeof *h->fr);
    h->nfr = xa(x, st_cells(x) * sizeof *h->nfr);
    for (i = 0; i < st_cells(x); i++)       /* every other stored cell first, so a frame address that reads one sees a new variable */
        if (st[i] && !frame_cand(x, st, i))
            s->loc[i] = st[i] & LS_STALE ? 0 : cell_fresh(x, i, r);
    for (i = x->sl.len; i < st_cells(x); i++)
        if (frame_cand(x, st, i)) {
            PsT m = frame_mem(x, s, i, in, st, wm, h);
            s->loc[i] = m ? m : cell_fresh(x, i, r);
        }
    return s;
}

/* E5: saves head t's region start s (after stale_carried and the base, which may re-make a stale cell) with the cells its back edges
 * must keep: those the loop leaves kept and that hold a term, except the length slots of a path allocation whose remakable cell the
 * loop makes stale or the start holds at 0 (a read of that cell re-makes them; until then they are unobservable). */
static void head_save(Ctx *x, St *s, uint32_t t, const uint8_t *st)
{
    size_t i, n = st_cells(x);
    HeadRef *h = &x->ref[t];
    h->v = xa(x, n * sizeof(PsT));
    h->keep = xa(x, n);
    for (i = 0; i < n; i++) {
        h->v[i] = s->loc[i];
        h->keep[i] = h->fr[i] ? KEEP_FRAME : !st[i] && s->loc[i];
    }
    for (i = 0; i < x->sl.len; i++) {
        int c;
        if (x->sl.data[i].kind != SK_LEN)
            continue;
        c = path_cell(x, x->sl.data[i].al);
        if (c >= 0 && (!s->loc[c] || (st[c] & LS_STALE)) && cell_remakable(x, c))
            h->keep[i] = 0;
    }
}

/* The next region to run: of those queued and not yet started (no ref), the one whose head is placed first (E2); 0 if none. */
static size_t next_region(const Ctx *x)
{
    size_t j, best = 0;
    for (j = 1; j < x->regs.len; j++)
        if (!x->ref[x->regs.data[j].blk].v && (!best || x->L->b.data[x->regs.data[j].blk].pos < x->L->b.data[x->regs.data[best].blk].pos))
            best = j;
    return best;
}

static void run_block(Ctx *x, St *s, uint32_t b)
{
    const CBlk *B = &x->L->b.data[b];
    size_t i;
    x->curblk = b;
    for (i = 0; i < B->st.len; i++)
        guard(x, do_stmt, s, B->st.data[i]);
    guard(x, do_term, s, b);
}

static void arrive(Ctx *x, St *s, uint32_t t, uint32_t from)
{
    if (!x->cut[t]) {
        s->next = x->pend[t];
        x->pend[t] = s;
        return;
    }
    {
        bool back = from != TN && x->body[(size_t)t * x->nblk + from];
        const HeadRef *h = &x->ref[t];
        size_t i;
        if (back) {                 /* E5: no cell the loop left kept may have changed */
            if (!h->v)
                unsup(x, "a loop changes a cell the loop scan missed");
            for (i = 0; i < st_cells(x); i++) {
                if (h->keep[i] == KEEP_FRAME ? !s->loc[i] || !frame_held(x, h, i, s->loc[i]) : h->keep[i] && s->loc[i] != h->v[i])
                    unsup(x, "a loop changes a cell the loop scan missed");
            }
        } else if (h->v)
            unsup(x, "a forward arrival after its region started");
        for (i = 0; i < x->inv.len; i++)
            if (x->inv.data[i].cut == t)
                add_goal(x, s, nd(x->L, x->inv.data[i].node)->loc,
                         back ? "invariant preserved" : "invariant holds on entry",
                         spec_term(x, s, x->inv.data[i].node, NULL));
        if (!back) {                /* E1; the region's invariants hold on this path, so they travel with it to the heads it reaches */
            const Region *g = &x->regs.data[x->cur];
            for (i = 0; i < g->nbase; i++)
                push_hy(s, g->base[i]);
            s->next = x->arr[t];
            x->arr[t] = s;
        }
        if (!x->queued[t]) {
            Region r;
            x->queued[t] = 1;
            r.blk = t; r.base = NULL; r.nbase = 0;
            vec_push(&x->regs, r);
        }
    }
}

/* ---- the run ---- */

static void put_loc(Checker *c, FILE *out, SrcLoc loc)
{
    SrcFile *f = srcmgr_file_of(c->sm, loc);
    uint32_t line = 0, col = 0;
    if (f)
        srcmgr_linecol(f, loc, &line, &col);
    fprintf(out, "%s:%u:%u", f ? f->name : "?", line, col);
}

/* A `sat` goal's counterexample, from z3's `((name value) ...)`: the parameters (p<slot>_<name>, read at their own width and sign) and
 * the lengths of the pointer parameters' allocations (len<alloc>, as $len(name)); locals and registers are the path's, not an input's. */
static void put_model(Ctx *x, FILE *out, const char *m)
{
    bool first = true;
    while (m && *m && *m != '(') m++;
    if (m) m++;
    while (m && *m) {
        const char *nm, *v, *e;
        char name[64];
        size_t k;
        unsigned long long u;
        unsigned bits;
        while (*m == ' ' || *m == '\n' || *m == '\r') m++;
        if (*m != '(') break;
        nm = ++m;
        while (*m && *m != ' ') m++;
        k = (size_t)(m - nm);
        if (k >= sizeof name || *m != ' ') break;
        memcpy(name, nm, k);
        name[k] = 0;
        v = ++m;
        while (*m && *m != ')') m++;
        e = m;
        if (*m) m++;
        if (e - v < 3 || v[0] != '#' || (v[1] != 'x' && v[1] != 'b')) continue;
        u = strtoull(v + 2, NULL, v[1] == 'x' ? 16 : 2);
        bits = (unsigned)(e - v - 2) * (v[1] == 'x' ? 4 : 1);
        if (name[0] == 'p' && name[1] >= '0' && name[1] <= '9') {
            char *us;
            size_t i = strtoul(name + 1, &us, 10);
            if (*us != '_' || i >= x->sl.len || !x->sl.data[i].param) continue;
            fprintf(out, "%s%s = ", first ? "      with " : ", ", sym_name(x, x->sl.data[i].sym));
            if (!x->sl.data[i].sgn)
                fprintf(out, "%llu", u);
            else {
                if (bits < 64 && (u >> (bits - 1) & 1))
                    u |= ~0ULL << bits;
                fprintf(out, "%lld", (long long)u);
            }
        } else if (!strncmp(name, "len", 3) && name[3] >= '0' && name[3] <= '9') {
            size_t i = strtoul(name + 3, NULL, 10);
            if (i >= x->al.len) continue;
            fprintf(out, "%s$len(%s) = %llu", first ? "      with " : ", ", x->al.data[i].name, u);
        } else
            continue;
        first = false;
    }
    if (!first) fputc('\n', out);
}

/* The assumptions the report states (Ctx.assume bit i selects entry i).  Entry 0 is always stated; the others appear between
 * it and "; proved provided ...". */
static const char *const assume_txt[] = {
    "pointer parameters are distinct allocations",
    "struct-pointer parameters point to at least one element",
    "calls are modelled by their contracts only (partial correctness)",
    "callee contracts are trusted (including those of unsupported or unproved functions, and a header prototype's, which is proved only where its definition is checked)",
    "there is no lifetime model (free and realloc are plain calls, and a local's address kept past its block is not tracked)",
    "a callee's contract is applied only when it is in view at the call (a contract declared after the call is not seen)",
    "for the objects and arrays held by pointer fields or elements, or returned by a call: a call does not re-point a pointer field, a pointer field is changed only by a store through its own struct type at its own offset, and one memory is not accessed, by the function or a callee, as integers of two widths or through a misaligned pointer"};

/* The run's solver: one z3 per Checker, started by the first goal and closed by prove_free, so a function with no goal starts
 * none.  Each query begins with (reset), so nothing carries from one function to the next. */
static PsSolver *solver(Ctx *x)
{
    char err[200];
    if (!x->c->psv) {
        char *memo;
        if (!(x->c->psv = ps_open("z3 -in -smt2", err, sizeof err))) {
            snprintf(x->why, sizeof x->why, "no solver: %s", err);
            longjmp(x->jb, 1);
        }
        memo = pm_dir();
        ps_memo(x->c->psv, memo);
        free(memo);
    }
    return x->c->psv;
}

static void analyse(Ctx *x, FILE *out)
{
    Cfg *L = x->L;
    size_t i, r;
    char nm[48];
    if (L->jout)                    /* the path would end at the jump, hiding siblings C may run first (PARKED: jump-out row) */
        unsup(x, "a jump out of, or a label inside, a statement expression whose value is used");
    inherit(x);
    scan_syms(x);
    seq_mark(x);
    x->racc = xa(x, (L->nreg ? L->nreg : 1) * sizeof *x->racc);
    x->rwalked = xa(x, L->e->nodes.len ? L->e->nodes.len : 1);
    for (i = 0; i < x->al.len; i++) {
        Alloc *a = &x->al.data[i];
        snprintf(nm, sizeof nm, "len%zu", i);
        a->len0 = a->nelem ? ps_bvc(&x->ps, 64, a->nelem) : ps_var(&x->ps, nm, PS_BV, 64);
    }
    st_entries(x);
    find_loops(x);
    x->pend = xa(x, (size_t)x->nblk * sizeof *x->pend);
    x->arr = xa(x, (size_t)x->nblk * sizeof *x->arr);
    x->ref = xa(x, (size_t)x->nblk * sizeof *x->ref);
    collect_specs(x);
    {
        Region r0;
        r0.blk = TN; r0.base = NULL; r0.nbase = 0;
        vec_push(&x->regs, r0);
    }
    for (r = 0; r < x->regs.len; ) {    /* region 0, then the queued region whose head is placed first (E2) */
        St *s;
        size_t g0 = x->goals.len, k;
        const uint8_t *in = r > 0 ? loop_nodes(x, x->regs.data[r].blk) : NULL, *ls = r > 0 ? loop_stores(x, in) : NULL;
        x->cur = (unsigned)r;
        x->base.len = 0;
        x->kills.len = 0;           /* a kill of another region is foreign anyway */
        s = r > 0 ? region_start(x, x->regs.data[r].blk, (unsigned)r, in, ls) : st_init(x);
        if (r > 0)
            stale_carried(x, s);
        if (r == 0) {
            for (k = 0; k < x->req.len; k++)
                vec_push(&x->reqt, spec_term(x, s, x->req.data[k], x->inh));
        }
        for (k = 0; k < x->al.len; k++)         /* b1: a struct pointer parameter points to at least one element */
            if (param_rec(x, (int)k))
                vec_push(&x->base, op2(x, PS_BVULT, ps_bvc(&x->ps, 64, 0), x->al.data[k].len0));
        for (k = 0; k < x->al.len; k++) {        /* b2: an object fits the address space (class_fit) */
            PsT h = class_fit(x, (int)k);
            if (h)
                vec_push(&x->base, h);
        }
        for (k = 0; k < x->reqt.len; k++)
            vec_push(&x->base, x->reqt.data[k]);
        if (r > 0) {
            Region *g = &x->regs.data[r];
            g->base = xa(x, x->inv.len * sizeof(PsT) + 1);
            for (k = 0; k < x->inv.len; k++)
                if (x->inv.data[k].cut == g->blk)
                    g->base[g->nbase++] = spec_term(x, s, x->inv.data[k].node, NULL);
            for (k = 0; k < g->nbase; k++)
                vec_push(&x->base, g->base[k]);
        }
        if (r > 0)
            head_save(x, s, x->regs.data[r].blk, ls);
        if (r == 0)
            arrive(x, s, x->ord[0], TN);
        else
            x->pend[x->regs.data[r].blk] = s;
        for (k = 0; k < L->npl; k++) {          /* the blocks in placed order: a block's forward predecessors come first */
            uint32_t b = x->ord[k];
            St *w = x->pend[b];
            if (w) {
                x->pend[b] = NULL;
                run_block(x, merge(x, w), b);
            }
        }
        for (k = g0; k < x->goals.len && !x->refs[0]; k++) {
            const Goal *g = &x->goals.data[k];
            PsSolver *sv = solver(x);
            int res = ps_prove(sv,&x->ps, x->base.data, x->base.len, g->conj, RLIMIT);
            const char *st = res == PS_VALID ? "proved" : res == PS_INVALID ? "not proved (sat)"
                           : res == PS_UNKNOWN ? "not proved (unknown)" : res == PS_TIMEOUT ? "not proved (timeout)"
                           : "not proved (solver error)";
            fputs("  ", out);
            put_loc(x->c, out, g->loc);
            fprintf(out, "  %-22s %s\n", st, g->label);
            if (res == PS_INVALID)
                put_model(x, out, ps_model(sv));
            if (res == PS_VALID)
                ++x->proved;
            else
                ++x->bad;
        }
        if (!(r = next_region(x)))
            break;
    }
    if (x->refs[0]) {
        snprintf(x->why, sizeof x->why, "%s", x->refs);
        longjmp(x->jb, 1);
    }
    (void)L;
}

void prove_func(Cfg *L, const uint32_t *ord, FILE *out)
{
    Ctx x;
    volatile unsigned unsupported = 0;
    size_t i;
    const char *fn = L->e->fsym ? cident(L->e->c, csym(L->e->c, L->e->fsym)->name) : "?";
    memset(&x, 0, sizeof x);
    x.L = L;
    x.assume = 1;
    x.c = L->e->c;
    x.ord = ord;
    x.gnode = TN;
    {
        FILE *buf = tmpfile();
        long len;
        if (!buf)
            buf = out;
        if (setjmp(x.jb)) {
            if (buf != out)
                fclose(buf);
            fprintf(out, "%s: unsupported: %s\n", fn, x.why);
            unsupported = 1;
        } else {
            analyse(&x, buf);
            if (buf != out) {
                char chunk[512];
                size_t n;
                len = ftell(buf);
                (void)len;
                rewind(buf);
                fprintf(out, "%s: assuming", fn);
                for (n = 0; n < sizeof assume_txt / sizeof *assume_txt; n++)
                    if (x.assume >> n & 1)
                        fprintf(out, "%s %s", n ? "," : "", assume_txt[n]);
                fprintf(out, "; proved provided no signed arithmetic overflows\n");
                while ((n = fread(chunk, 1, sizeof chunk, buf)) > 0)
                    fwrite(chunk, 1, n, out);
                fclose(buf);
            }
            fprintf(out, "%s: %u proved, %u not proved, 0 unsupported\n", fn, x.proved, x.bad);
        }
    }
    if ((x.bad || unsupported) && x.c->opt.tast_bad)
        ++*x.c->opt.tast_bad;
    for (i = 0; i < x.sts.len; i++)
        vec_free(&x.sts.data[i]->hy);
    for (i = 0; x.racc && i < L->nreg; i++)
        vec_free(&x.racc[i]);
    vec_free(&x.sts);
    vec_free(&x.base);
    for (i = 0; i < x.blobs.len; i++)
        free(x.blobs.data[i]);
    vec_free(&x.blobs);
    ps_free(&x.ps);
    vec_free(&x.sl); vec_free(&x.al); vec_free(&x.lb); vec_free(&x.fa); vec_free(&x.inv); vec_free(&x.ens); vec_free(&x.req); vec_free(&x.psym);
    vec_free(&x.reqt); vec_free(&x.goals); vec_free(&x.regs); vec_free(&x.acc); vec_free(&x.kills);
}
