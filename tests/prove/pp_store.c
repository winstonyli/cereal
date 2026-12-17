/* W (docs/PROVE_POINTEE_C1_PLAN.md): a pointer store changes no memory term; it makes its cell (holder allocation, byte offset) stale.
 * A load of a stale cell gives each of its path objects a new object when nothing else names them (cell_read), else refuses. */
struct S { char *buf; long n; char *p; };
struct C { struct C *top; struct C *prev; int v; };
struct H { struct S *in; };
char *mk(void);
void use(char *a, char *b);
void take(char **pp);

/* what translates */
void ctor(struct S *s, char *a, long n) { s->buf = a; s->n = n; s->p = a; }
void link(struct C *c, struct C *x) { x->prev = c->top; c->top = x; }
void clear_after(struct S *s, long n)
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    for (long i = 0; i < n; i++)
        s->buf[i] = 0;
    s->buf = 0;
}
void null_store(struct S *s) { s->p = 0; }
void out_param(char **out, char *q) { *out = q; }
int alias_before(struct S *s, char *a)
{
#pragma cereal requires $len(s->buf) >= 101
    char *b = s->buf;
    s->buf = a;
    return b[100];
}
void bump(struct S *s) { ++s->p; }
int as_value(struct S *s, char *q) { if ((s->p = q)) return 1; return 0; }
int other_field(struct S *s, char *a)
{
#pragma cereal requires $len(s->buf) >= 1
    s->p = a;
    return s->buf[0];
}
void fill(char **out, long n, char *q)
{
#pragma cereal requires n >= 0 && $len(out) >= (unsigned long)n
    for (long i = 0; i < n; i++)
        out[i] = q;
}
void local_obj(char *q) { struct S o; o.p = q; o.n = 1; }

/* a load after the function may have re-pointed the cell: a new object, so the bounds are not proved */
int read_back(struct S *s, char *a) { s->buf = a; return s->buf[100]; }
int cond_store(struct S *s, char *a, int c) { if (c) s->buf = a; return s->buf[100]; }
int loop_carry(struct S *s, char *a, long n)
{
    int r = 0;
    for (long i = 0; i < n; i++) { r += s->buf[0]; s->buf = a; }
    return r;
}
int outer_inner(struct S *s, char *a, long n)
{
    int r = 0;
    for (long i = 0; i < n; i++) {
        for (long j = 0; j < n; j++)
            r += s->buf[0];
        s->buf = a;
    }
    return r;
}
int before_loop(struct S *s, char *a, long n)
{
    int r = 0;
    s->buf = a;
    for (long i = 0; i < n; i++)
        r += s->buf[0];
    return r;
}
int elem_back(char **out, char *q, long i) { out[i] = q; return out[0][5]; }
void elem_holder(struct S **ss, char *q) { ss[0]->p = q; }
void elem_holder_i(struct S **ss, char *q, long i) { ss[i]->p = q; }
void path_holder_elem(struct H **hh, char *q) { hh[0]->in->p = q; }
void arg_order1(struct S *a, char *q) { use(a->p, a->p = q); }
void arg_order2(struct S *a, char *q) { use(a->p = q, a->p); }
void ens(struct S *s, char *a)
{
#pragma cereal ensures $len(s->buf) >= 1
    s->buf = a;
}
int inv(struct S *s, char *a, long n)
{
    int r = 0;
    for (long i = 0; i < n; i++) {
#pragma cereal invariant $len(s->buf) >= 1
        s->buf = a;
    }
    return r;
}
#pragma cereal requires $len(s->buf) >= 1
int need(struct S *s);
int callee_req(struct S *s, char *a)
{
#pragma cereal requires $len(s->buf) >= 1
    int r = s->buf[0];
    s->buf = a;
    return r + need(s);
}
void int_alloc(char *buf, char *q) { *(char **)buf = q; }
void view(struct S *s, char *q) { s->p = q; ((char **)s)[1] = q; }
void post_inc(struct S *s) { s->p++; }
void addr_field(struct S *s) { take(&s->buf); }
void copy(struct S *s, struct S *t) { *s = *t; }
int sib_init(struct S *s, char *q) { long v[2] = { (s->p = q, 1), (s->p = q, 2) }; return s->p[0] + (int)v[0]; }

/* the stale cell joins as stale, and a store on one side of a branch is enough */
int join(struct S *s, char *a, int c)
{
#pragma cereal requires $len(s->buf) >= 1
    int r = s->buf[0];
    if (c) s->buf = a; else r++;
    return r + s->buf[0];
}

/* ---- a call beside a sibling that re-points a field its contract reads: the contract reads a stale cell (seq_hide), since the
 * sibling's store may run before the call, so it sees a new object and the requires is not proved.  The integer case is `sib_int`:
 * the contract sees a fresh array. ---- */
int add2(int a, int b);
int need9(struct S *s)
{
#pragma cereal requires $len(s->p) >= 9
    return s->p[8];
}
int needn(struct S *s)
{
#pragma cereal requires s->n == 3
    return 0;
}
int sib_post(struct S *s)       /* not proved: `*s->p++` may run first */
{
#pragma cereal requires $len(s->p) >= 9
    return add2(need9(s), *s->p++);
}
int sib_store(struct S *s, char *a)     /* not proved */
{
#pragma cereal requires $len(s->p) >= 9 && $len(a) >= 1
    return add2(need9(s), (s->p = a)[0]);
}
int sib_after(struct S *s, char *a)     /* not proved: the same with the store on the left */
{
#pragma cereal requires $len(s->p) >= 9 && $len(a) >= 1
    return add2((s->p = a)[0], need9(s));
}
int sib_fresh(struct S *s)      /* not proved: a fresh store beside the call */
{
#pragma cereal requires $len(s->p) >= 9
    return add2(need9(s), (s->p = mk())[0]);
}
int sib_other(struct S *s, char *a)     /* translates: the sibling stores another field */
{
#pragma cereal requires $len(s->p) >= 9 && $len(a) >= 1
    return add2(need9(s), (s->buf = a)[0]);
}
int sib_seq(struct S *s, char *a)       /* translates: the comma sequences the call first */
{
#pragma cereal requires $len(s->p) >= 9 && $len(a) >= 1
    return (need9(s), (s->p = a)[0]);
}
int sib_int(struct S *s)        /* not proved: the requires reads a field the sibling increments */
{
#pragma cereal requires s->n == 3
    return add2(needn(s), (int)s->n++);
}
