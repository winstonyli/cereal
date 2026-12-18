/* A record stored from a call result (docs/PROVE_STRUCT_COPY_PLAN.md, C1, task T3): `dst = f(...)`, a statement, or `struct T t = f(...)`.
 * The call runs as a statement of its own, its value discarded; the destination takes one store per leaf from a fresh local the call
 * leaves, so nothing is known of the result but what the callee's contract says of its arguments.  Each probe is a `_t` (proved) and
 * an `_f` (not proved: it holds for no contract, or in only one order the standard allows) or a refusal. */
struct R { int i; int j; };
struct N { struct R in; int k; };
struct P { int *p; int i; };
struct R mk(int x);
struct R mkv(int x, ...);
struct R mko();
struct R pass(struct R r);
#pragma cereal ensures p->i == 0
struct R cE(struct R *p, int x);
#pragma cereal ensures p->j == 1 && q->i == 2
struct R cG(struct R *p, struct R *q);
#pragma cereal ensures p->i == 0 && q->i == 7
struct R cH(struct R *p, struct R *q);
struct N mkn(int x);
struct P mkp(int x);

/* each call is its own result */
int fresh_t(struct R *d, int x)
{
#pragma cereal requires $len(d) >= 2
#pragma cereal ensures return == 1
    d[0] = mk(x); d[1] = mk(x);
    return d[0].i == d[0].i && d[1].j == d[1].j && 1;
}
int fresh_f(struct R *d, int x)
{
#pragma cereal requires $len(d) >= 2
#pragma cereal ensures return == 1
    d[0] = mk(x); d[1] = mk(x);
    return d[0].i == d[1].i && 1;
}
int local_t(int x)
{
#pragma cereal ensures return == 1
    struct R t = mk(x); struct R u = mk(x);
    return t.i == t.i && u.j == u.j && 1;
}
int local_f(int x)
{
#pragma cereal ensures return == 1
    struct R t = mk(x); struct R u = mk(x);
    return t.i == u.i && 1;
}
int assign_f(struct R *d, int x)
{
#pragma cereal requires $len(d) >= 1
#pragma cereal ensures return == 1
    struct R t = mk(x); *d = t; t = mk(x);
    return d->i == t.i && 1;
}
/* each iteration is its own result */
int loop_t(struct R *d, unsigned n)
{
#pragma cereal requires $len(d) >= 4 && n <= 4
#pragma cereal ensures return == 1
    unsigned q;
    for (q = 0; q < n; q++) {
#pragma cereal invariant q <= n
        d[q] = mk(q);
    }
    return d[0].i == d[0].i && 1;
}
int loop_f(struct R *d)
{
#pragma cereal requires $len(d) >= 2
#pragma cereal ensures return == 1
    unsigned q;
    for (q = 0; q < 2; q++)
        d[q] = mk(q);
    return d[0].i == d[1].i && 1;
}
int loop_local_f(struct R *d, unsigned n)
{
#pragma cereal requires $len(d) >= 2 && n >= 2 && n <= 3
#pragma cereal ensures return == 1
    unsigned q; int a = 0, b = 0;
    for (q = 0; q < n; q++) {
#pragma cereal invariant q <= n
        struct R t = mk(q);
        if (q == 0) a = t.i; else b = t.i;
    }
    return a == b && 1;
}
/* the call still runs: what its contract says of its arguments holds after it */
int effect_t(struct R *d, struct R *p, int x)
{
#pragma cereal requires $len(d) >= 1 && $len(p) >= 1
#pragma cereal ensures return == 1
    p->i = 1; *d = cE(p, x);
    return p->i == 0 && 1;
}
int effect_f(struct R *d, struct R *p, int x)
{
#pragma cereal requires $len(d) >= 1 && $len(p) >= 1
#pragma cereal ensures return == 1
    p->i = 1; *d = cE(p, x);
    return p->i == 1 && 1;
}
int effect_local_t(struct R *p, int x)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
    struct R t = cE(p, x);
    return p->i == 0 && 1;
}
int effect_local_f(struct R *p, int x)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
    struct R t = cE(p, x);
    return p->i == 1 && 1;
}
/* the result replaces the destination's leaves, after the call */
int overwrite_t(struct R *d, struct R *e)
{
#pragma cereal requires $len(d) >= 1 && $len(e) >= 1
#pragma cereal ensures return == 1
    *d = cG(d, e);
    return e->i == 2 && 1;
}
int overwrite_f(struct R *d, struct R *e)
{
#pragma cereal requires $len(d) >= 1 && $len(e) >= 1
#pragma cereal ensures return == 1
    *d = cG(d, e);
    return d->j == 1 && e->i == 2 && 1;
}
int overwrite_i_f(struct R *d, struct R *e)
{
#pragma cereal requires $len(d) >= 1 && $len(e) >= 1
#pragma cereal ensures return == 1
    *d = cG(e, d);
    return d->i == 2 && e->j == 1 && 1;
}
/* a destination that is another element than the one the contract names keeps what the contract says */
int elem_t(struct R *d, struct R *e)
{
#pragma cereal requires $len(d) >= 2 && $len(e) >= 1
#pragma cereal ensures return == 1
    d[1] = cH(e, d);
    return d[0].i == 7 && e->i == 0 && 1;
}
int elem_f(struct R *d, struct R *e)
{
#pragma cereal requires $len(d) >= 2 && $len(e) >= 1
#pragma cereal ensures return == 1
    d[0] = cH(e, d);
    return d[0].i == 7 && e->i == 0 && 1;
}
/* the destination's address is read before or after the call, either way: a memory read in it is refused (the callee sets e->i to 0
 * and d[0].i to 7; the explicit orders differ), and so is an effect */
int order_refused(struct R *d, struct R *e)
{
#pragma cereal requires $len(d) >= 2 && $len(e) >= 1
#pragma cereal ensures return == 1
    e->i = 1; d[e->i] = cH(e, d);
    return d[0].i == 7 && 1;
}
int order_call_first_t(struct R *d, struct R *e)
{
#pragma cereal requires $len(d) >= 2 && $len(e) >= 1
#pragma cereal ensures return == 1
    struct R t = cH(e, d);
    e->i = 1; d[e->i] = t;
    return d[0].i == 7 && 1;
}
int order_call_first_g(struct R *d, struct R *e)
{
#pragma cereal requires $len(d) >= 2 && $len(e) >= 1
#pragma cereal ensures return == 1
    e->i = 1; struct R t = cH(e, d); d[e->i] = t;
    return d[0].i == 7 && 1;
}
int order_effect_refused(struct R *d, unsigned i)
{
#pragma cereal requires $len(d) >= 4 && i < 3
#pragma cereal ensures return == 1
    d[i++] = mk(1);
    return 1;
}
int order_reg_t(struct R *d, unsigned i)
{
#pragma cereal requires $len(d) >= 4 && i < 3
#pragma cereal ensures return == 1
    d[i + 1] = mk(1);
    return d[i + 1].j == d[i + 1].j && 1;
}
/* an argument that assigns is unsequenced with a read of the same object in the destination */
int args_refused(struct R *d, unsigned i)
{
#pragma cereal requires $len(d) >= 4 && i < 3
#pragma cereal ensures return == 1
    d[i] = mk(i++);
    return 1;
}
int args_t(struct R *d, unsigned i)
{
#pragma cereal requires $len(d) >= 4 && i < 3
#pragma cereal ensures return == 1
    d[i] = mk(i + 1);
    return d[i].i == d[i].i && 1;
}
int args_local_f(unsigned i)
{
#pragma cereal ensures return == 1
    struct R t = mk(i++ + i);
    return 1;
}
/* a member that is a record */
int nested_t(struct N *m, int x)
{
#pragma cereal requires $len(m) >= 2
#pragma cereal ensures return == 1
    m[1].in = mk(x);
    return m[1].in.i == m[1].in.i && 1;
}
int nested_f(struct N *m, int x)
{
#pragma cereal requires $len(m) >= 2
#pragma cereal ensures return == 1
    m[1].k = 5; m[1].in = mk(x);
    return m[1].k == 5 && 1;
}
int whole_t(struct N *m, int x)
{
#pragma cereal requires $len(m) >= 2
#pragma cereal ensures return == 1
    m[1] = mkn(x);
    return m[1].k == m[1].k && m[1].in.j == m[1].in.j && 1;
}
int whole_f(struct N *m, int x)
{
#pragma cereal requires $len(m) >= 2
#pragma cereal ensures return == 1
    m[1] = mkn(x);
    return m[1].k == m[1].in.i && 1;
}
/* what is left alone, and so refused as before */
int init_member_refused(int x)
{
#pragma cereal ensures return == 1
    struct N n = { mk(x) };
    return n.k == 0 && 1;
}
int chain_refused(struct R *d, int x)
{
#pragma cereal requires $len(d) >= 2
#pragma cereal ensures return == 1
    d[0] = d[1] = mk(x);
    return d[0].i == d[1].i && 1;
}
int cond_refused(struct R *d, int c, int x)
{
#pragma cereal requires $len(d) >= 1
#pragma cereal ensures return == 1
    *d = c ? mk(x) : mk(x + 1);
    return d->i == d->i && 1;
}
int comma_refused(struct R *d, int x)
{
#pragma cereal requires $len(d) >= 1
#pragma cereal ensures return == 1
    *d = (x, mk(x));
    return d->i == d->i && 1;
}
int expr_refused(struct R *d, int x)
{
#pragma cereal requires $len(d) >= 1
#pragma cereal ensures return == 1
    d->i = mk(x).j;
    return d->i == x && 1;
}
int passed_refused(struct R *d, int x)
{
#pragma cereal requires $len(d) >= 1
#pragma cereal ensures return == 1
    *d = pass(mk(x));
    return d->i == d->j && 1;
}
int indirect_refused(struct R *d, struct R (*fp)(int), int x)
{
#pragma cereal requires $len(d) >= 1
#pragma cereal ensures return == 1
    *d = fp(x);
    return d->i == d->i && 1;
}
int indirect_local_refused(struct R (*fp)(int), int x)
{
#pragma cereal ensures return == 1
    struct R t = fp(x);
    return t.i == t.i && 1;
}
int variadic_record_result(struct R *d, int x)
{
#pragma cereal requires $len(d) >= 1
#pragma cereal ensures return == 1
    *d = mkv(x, 1);
    return d->i == d->i && 1;
}
int unprototyped_record_result(struct R *d, int x)
{
#pragma cereal requires $len(d) >= 1
#pragma cereal ensures return == 1
    *d = mko(x);
    return d->i == d->i && 1;
}
int volatile_refused(volatile struct R *d, int x)
{
#pragma cereal requires $len(d) >= 1
#pragma cereal ensures return == 1
    *d = mk(x);
    return 1;
}
int pointer_leaf(struct P *d, int x)
{
#pragma cereal requires $len(d) >= 1
#pragma cereal ensures return == 1
    *d = mkp(x);
    return d->i == d->i && 1;
}
int pointer_leaf_read(struct P *d, int x)
{
#pragma cereal requires $len(d) >= 1 && $len(d->p) >= 1
#pragma cereal ensures return == 1
    *d = mkp(x);
    return d->p[0] == d->p[0] && 1;
}
int args_store_refused(struct R *d, unsigned i)
{
#pragma cereal requires $len(d) >= 4 && i < 3
#pragma cereal ensures return == 1
    d[i] = mk(i = 2);
    return 1;
}
struct S { struct R *r; int k; };
int ptr_read_refused(struct S *s, int x)
{
#pragma cereal requires $len(s) >= 1 && $len(s->r) >= 1
#pragma cereal ensures return == 1
    *s->r = mk(x);
    return s->r->i == s->r->i && 1;
}
int ptr_read_idx_refused(struct S *s, int x)
{
#pragma cereal requires $len(s) >= 1 && $len(s->r) >= 2 && s->k >= 0 && s->k < 2
#pragma cereal ensures return == 1
    s->r[s->k] = mk(x);
    return 1;
}
/* the declaration being initialised is the object the callee is given: the stores overwrite it, so nothing the contract says of *p holds
 * afterwards (x01, x02, y3, y4 are claims that would be false; the callee runs, then t takes the result) */
#pragma cereal ensures p->i == 0 && p->j == 0
struct R cZ(struct R *p, int x);
int self_i_f(int x)
{
#pragma cereal ensures return == 1
    struct R t = cE(&t, x);
    return t.i == 0 && 1;
}
int self_ij_f(int x)
{
#pragma cereal ensures return == 1
    struct R t = cZ(&t, x);
    return t.i == t.j && 1;
}
int self_off_f(int x)
{
#pragma cereal ensures return == 1
    struct R t = cE(&t + 0, x);
    return t.i == 0 && 1;
}
int self_copy_f(int x)
{
#pragma cereal requires x >= 0 && x <= 3
#pragma cereal ensures return == 1
    struct R t = cE(&t, x);
    struct R u = t;
    return u.i == 0 && 1;
}
/* a callee that recurses and is given the destination: the call runs first, then d takes the result (stores before the call would
 * leave d->i == 0 from the contract) */
#pragma cereal ensures p->i == 0
struct R rc(struct R *p, int n);
int recur_f(struct R *d, int n)
{
#pragma cereal requires $len(d) >= 1 && n >= 0 && n < 3
#pragma cereal ensures return == 1
    *d = rc(d, n);
    return d->i == 0 && 1;
}
/* a record call as a statement is a discarded result, not a store to split (sp_stmt's statement test: a record-typed statement that
 * is not a store is left alone) */
int discard_t(int x)
{
#pragma cereal ensures return == 1
    mk(x);
    return 1;
}
int discard_f(int x)
{
#pragma cereal ensures return == 2
    mk(x);
    return 1;
}
int recur_t(struct R *d, int n)
{
#pragma cereal requires $len(d) >= 1 && n >= 0 && n < 3
#pragma cereal ensures return == 1
    *d = rc(d, n);
    return d->i == d->i && 1;
}
/* a `?:`, `&&`, `||` or statement expression in the destination or in an argument is a register after lowering, and the register's
 * statements are roots of their own the call shares nothing with: the memory read or the store they hold is the one the destination and
 * argument tests refuse.  `dmem_f` holds only if the callee runs after the index read (it runs first in C: d[0].i is then 0); the
 * others are `d[i] = f(...)` with an unsequenced access, which the scalar twin owes (`ca_s`, `se_s`, `dq_s` of the review) */
int mki(int x);
int cond_dst_mem_refused(struct R *d, struct R *e, int c)
{
#pragma cereal requires $len(d) >= 2 && $len(e) >= 1 && c == 1
#pragma cereal ensures return == 1
    e->i = 1;
    d[c ? e->i : 1] = cH(e, d);
    return d[0].i == 7 && 1;
}
int cond_arg_post_refused(struct R *d, unsigned i, int c)
{
#pragma cereal requires $len(d) >= 4 && i < 2
#pragma cereal ensures return == 1
    d[i] = mk(c ? i++ : 0);
    return 1;
}
int and_arg_store_refused(struct R *d, unsigned i, int c)
{
#pragma cereal requires $len(d) >= 4 && i < 2
#pragma cereal ensures return == 1
    d[i] = mk(c && (i = 3));
    return 1;
}
int stmtexpr_arg_refused(struct R *d, unsigned i)
{
#pragma cereal requires $len(d) >= 4 && i < 2
#pragma cereal ensures return == 1
    d[i] = mk(({ i++; }));
    return 1;
}
int cond_dst_post_refused(struct R *d, unsigned i, int c)
{
#pragma cereal requires $len(d) >= 4 && i < 2
#pragma cereal ensures return == 1
    d[c ? i++ : 0] = mk(i);
    return 1;
}
int cond_arg_scalar_s(int *d, unsigned i, int c)
{
#pragma cereal requires $len(d) >= 4 && i < 2
#pragma cereal ensures return == 1
    d[i] = mki(c ? i++ : 0);
    return 1;
}
/* A register in the arguments of a call whose destination reads nothing (a local record): the statements that fill the register cannot
 * meet a read in the destination, so the split takes it.  (A destination that reads memory is spilled to a register itself whenever
 * the arguments hold one, and sp_inert refuses that: the *_refused cases above.) */
int reg_arg_local(int c)
{
#pragma cereal ensures return == 1
    struct R t;
    t = mk(c ? 1 : 0);
    return t.j == t.j && 1;
}
int reg_arg_and_local(int c, int k)
{
#pragma cereal ensures return == 1
    struct R t;
    t = mk(c && k);
    return t.j == t.j && 1;
}
int reg_arg_store_false(int c)   /* the argument's store to t.i is overwritten by the result: gcc returns 0 */
{
#pragma cereal ensures return == 1
    struct R t;
    t.i = 0;
    t = mk(c ? (t.i = 1) : 0);
    return t.i == 0 && 1;
}
