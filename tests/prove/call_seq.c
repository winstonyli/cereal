/* Indeterminately sequenced siblings (x1 T2, docs/PROVE_UNSEQ_PLAN.md): a call's body may run before or after each access in
 * another operand (6.5.2.2p10), and initializer elements in any order (6.7.9p23).  An access a sibling may write reads a fresh
 * value, a store to it is havoced after it, and a callee's contract sees fresh arrays for what a sibling may write, so a goal
 * proves only when it holds in every order. */
struct S2 { int x, y; };
int f(int);
int gp(int *);
int fp(struct S2 *);
int poke(void);
void stash(int *);
#pragma cereal ensures p->x == 1
int setx(struct S2 *p);
#pragma cereal requires p->x == 1
int getx(struct S2 *p);
#pragma cereal ensures p->x == 5
int fq(struct S2 *p);
#pragma cereal requires p->x == 0
#pragma cereal ensures p->x == 5
int fq0(struct S2 *p);
#pragma cereal requires p->x == 0
int fp0(struct S2 *p);

/* not proved: each holds in one order only */
int stored_read(int *a, int *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) == 2
    a[0] = 1;
    return b[a[0]] + gp(a);
}
/* a call may write every field array (as it is havoced after one), not only those its arguments reach: b[0] through an alias the
 * callee keeps, v[0] through the address stash kept */
int disjoint(int *a, int *b, int *c)
{
#pragma cereal requires $len(b) >= 1 && $len(c) == 2
    b[0] = 1;
    return c[b[0]] + gp(a);
}
int noptr_call(int *a, int *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) == 1
    a[0] = 0;
    return b[a[0] + poke() * 0];
}
int escaped(int *b)
{
#pragma cereal requires $len(b) == 1
    int v[1];
    stash(v);
    v[0] = 0;
    return b[v[0] + poke() * 0];
}
int callfirst(struct S2 *p, int *b)
{
#pragma cereal requires $len(b) == 10
    p->x = 100;
    return fq(p) + b[p->x];
}
int spec_pair(struct S2 *p)
{
    p->x = 0;
    return setx(p) + getx(p);
}
int store_sib(struct S2 *p)
{
    p->x = 0;
    return fp0(p) + (p->x = 1);
}
int pre_post(struct S2 *p, int *b)
{
#pragma cereal requires $len(b) == 2
    int t;
    p->x = 0;
    t = fq0(p) + (p->x = 1);
    return b[p->x] + t;
}
int init_slot(int n, int *b)
{
#pragma cereal requires n == 5 && $len(b) == 1
    struct S2 s = { n = 0, b[n] };
    return s.x;
}
int init_ptr(int *a)
{
#pragma cereal requires $len(a) == 1
    int *p = a;
    struct S2 s = { *p, *p++ };
    return s.x;
}
int arg_sib(int *a)
{
#pragma cereal requires $len(a) >= 1
    return f(a[0]) + (a[0] = 1);
}

/* no poisoned or unsequenced goal */
int unused(int *a, int n)
{
    return gp(a) + n;
}
int call_idx(int *a, int n)
{
#pragma cereal requires n >= 0 && n < $len(a)
    return gp(a) + a[n];
}
int read_sib(struct S2 *p, int *b)
{
#pragma cereal requires $len(b) == 6
    int t;
    p->x = 0;
    t = fq(p) + p->y;
    return b[p->x] + t;
}
int slot_store(int n, int x)
{
    return (n = 1) + f(x);
}
int idx_call(int *a)
{
    return a[gp(a)];
}
int idx_call_st(int *a)
{
    a[gp(a)] = 1;
    return 0;
}
int store_call(int *a, struct S2 *s)
{
#pragma cereal requires $len(a) >= 1
    a[0] = gp(a);
    s->x = fp(s);
    return 0;
}
int call_arg(int n)
{
    n = f(n++);
    return n;
}
int two_calls_nofa(int n, int x)
{
    return f(n) + f(x);
}
