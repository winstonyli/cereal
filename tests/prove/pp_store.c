/* W (docs/PROVE_POINTEE_C1_PLAN.md): a pointer store changes no memory term; it makes its cell (holder allocation, byte offset) stale,
 * and a stale cell refuses to load.  So a function that writes pointers and never reads them back translates. */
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

/* what refuses: a load after the function may have re-pointed the cell */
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
