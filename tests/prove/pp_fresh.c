/* A fresh store (docs/PROVE_READBACK_PLAN.md): a call's result stored straight into a pointer field that nothing else names keeps the
 * cell on its path allocation and makes that allocation's length a fresh state term, so the field can be read back. */
struct I { int x; };
struct S { char *buf; long n; struct I *in; struct S *nx; };
char *mk(long n);
struct I *mki(void);
long h(long i);
int two(char *a, char *b);

/* ---- what translates ---- */
char *lazy(struct S *s) { if (!s->buf) s->buf = mk(8); return s->buf; }
int lazy_req(struct S *s)       /* proved: the requires rules out the storing path */
{
#pragma cereal requires $len(s->buf) >= 101
    if (!s->buf) s->buf = mk(8);
    return s->buf[100];
}
int lazy_bare(struct S *s)      /* not proved: the stored object's length is unknown */
{
    if (!s->buf) s->buf = mk(8);
    return s->buf[0];
}
void then_loop(struct S *s, long n)
{
    s->buf = mk(n);
    for (long i = 0; i < n; i++)
        s->buf[h(i)] = 0;
}
int in_loop(struct S *s, long n)
{
    int r = 0;
    for (long i = 0; i < n; i++) { s->buf = mk(8); r += s->buf[0]; }
    return r;
}
int after_ordinary(struct S *s, char *a, int c)
{
    s->buf = a;
    if (c) { s->buf = mk(8); return s->buf[0]; }
    return 0;
}
int pointee(struct S *s) { s->in = mki(); s->in->x = 3; return s->in->x; }
int cast_call(struct S *s) { s->in = (struct I *)mk(8); return s->in->x; }

/* ---- an ordinary store still (same report as before) ---- */
int idx(struct S *s, int i)
{
#pragma cereal requires $len(s) > 3 && $len(s->buf) >= 1
    int r = s->buf[0];
    s[i & 3].buf = mk(8);
    return r;
}
int idx0(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 1
    int r = s->buf[0];
    s[0].buf = mk(8);
    return r;
}
int plus1(struct S *s)
{
#pragma cereal requires $len(s) >= 2 && $len(s->buf) >= 1
    int r = s->buf[0];
    (s + 1)->buf = mk(8);
    return r;
}
int local_off(struct S *s)
{
#pragma cereal requires $len(s) >= 2 && $len(s->buf) >= 1
    struct S *q = s;
    int r = s->buf[0];
    q++;
    q->buf = mk(8);
    return r;
}

/* ---- what stays refused: something else names the path object (path_named) ---- */
int alias_read(struct S *s) { char *o = s->buf; s->buf = mk(8); s->buf[0] = 2; return 10 / (o[0] - 1); }
int alias_entry(struct S *s) { char *o = s->buf; o++; s->buf = mk(8); s->buf[0] = 2; return 10 / (o[0] - 1); }
int child(struct S *s) { s->nx->buf[0] = 2; s->nx = (struct S *)mk(8); return s->nx->buf[0]; }

/* ---- not fresh stores, so the read is of a stale cell: a new object (cell_read), not proved ---- */
int idx_after(struct S *s, char *a, int i) { s->buf = a; s[i].buf = mk(8); a[0] = 1; s->buf[0] = 2; return 10 / (a[0] - 2); }
int not_call(struct S *s, char *a) { s->buf = a; return s->buf[0]; }
/* the stale read is still an access: unsequenced against a sibling store to the same cell (j == 0) */
int unseq_store_read(struct S *s, long j, char *b)
{
#pragma cereal requires $len(s) >= 4 && j >= 0 && j < 4
    return ((s[j].buf = b), 0) + (s->buf != 0);
}
int unseq_stale_store_read(struct S *s, long i, long j, char *a, char *b)
{
#pragma cereal requires $len(s) >= 4 && i >= 0 && i < 4 && j >= 0 && j < 4
    s[i].buf = a;
    return ((s[j].buf = b), 0) + (s->buf != 0);
}
/* initialiser elements are indeterminately sequenced: the read may run before the store, so `ensures` must not be proved (refused) */
int init_order(struct S *s, char *a, char *c)
{
#pragma cereal requires $len(s) >= 1 && $len(a) >= 1 && $len(c) >= 1
#pragma cereal ensures return == 0
    int u;
    s->buf = a;
    int w[2] = { (s->buf = c, 1), u = s->buf[0] };
    return s->buf[0] - u;
}
int unseq_stale_read_store(struct S *s, long i, long j, char *a, char *b)
{
#pragma cereal requires $len(s) >= 4 && i >= 0 && i < 4 && j >= 0 && j < 4
    s[i].buf = a;
    return (s->buf != 0) + ((s[j].buf = b), 0);
}

/* ---- what must not be proved ---- */
int old_len(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 101
    s->buf = mk(8);
    return s->buf[100];
}
int old_content(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 1
    s->buf[0] = 1;
    s->buf = mk(8);
    if (s->buf[0] != 1) return 1 / (int)s->n;
    return 0;
}
int null_after(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 1
    s->buf = mk(8);
    if (!s->buf) return 1 / (int)s->n;
    return 0;
}
int loop_after(struct S *s, long n)         /* a store before the loop: the loop's length is not the entry one */
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    s->buf = mk(8);
    for (long i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && i <= n
        s->buf[i] = 0;
    }
    return 0;
}
int unseq(struct S *s)          /* pinned on its "unsequenced access" line; the goals after it on the path are conditional on it */
{
#pragma cereal requires $len(s->buf) >= 101
    return two(s->buf, s->buf = mk(8));
}

/* ---- what stays proved ---- */
int loop_before(struct S *s, long n)        /* the store comes after the loop */
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    for (long i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && i <= n
        s->buf[i] = 0;
    }
    s->buf = mk(8);
    return 0;
}
int null_before(struct S *s, int c)
{
#pragma cereal requires $len(s->buf) >= 1
    int r = 0;
    if (!s->buf) r = 1 / (int)s->n;        /* dead: a pointer with an element is not null */
    if (c) s->buf = mk(8);
    return r;
}

/* ---- specs and other holders ---- */
void ens_len(struct S *s)       /* not proved: the ensures speaks of the fresh length */
{
#pragma cereal requires $len(s->buf) >= 8
#pragma cereal ensures $len(s->buf) >= 8
    s->buf = mk(8);
}
void ens_join(struct S *s, int c)       /* proved: the path that does not store keeps the entry length */
{
#pragma cereal requires $len(s->buf) >= 8
#pragma cereal ensures c || $len(s->buf) >= 8
    if (c) s->buf = mk(8);
}
void inv_len(struct S *s, long n)       /* the invariant holds on entry and is not preserved: the loop re-makes the length */
{
#pragma cereal requires $len(s->buf) >= 8
    for (long i = 0; i < n; i++) {
#pragma cereal invariant $len(s->buf) >= 8
        s->buf = mk(8);
    }
}
int path_holder(struct S *s) { s->nx->in = mki(); return s->nx->in->x; }
int local_holder(void) { struct S o; o.n = 0; o.in = mki(); return o.in->x; }
