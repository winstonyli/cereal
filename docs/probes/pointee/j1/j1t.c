struct I { int x; int a[4]; };
struct S { char *buf; long n; struct I *in; struct S *nx; };
char *mk(long n);
struct I *mki(void);
void use(char *a);
long h(long i);

/* should translate */
char *lazy(struct S *s) { if (!s->buf) s->buf = mk(8); return s->buf; }
int lazy_read(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 101
    if (!s->buf) s->buf = mk(8);
    return s->buf[100];            /* not proved: the stored path has a fresh length */
}
int keep_len(struct S *s, int c)
{
#pragma cereal requires $len(s->buf) >= 101
    if (c) s->n = 1;
    return s->buf[100];            /* proved: no store */
}
int after(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 101
    s->buf = mk(8);
    return s->buf[100];            /* must be not proved */
}
int contents(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 1
    s->buf[0] = 1;
    s->buf = mk(8);
    if (s->buf[0] != 1) return 1 / (int)s->n;   /* must be not proved (division reachable) */
    return 0;
}
void grow(struct S *s, long n)
{
    s->buf = mk(n);
    for (long i = 0; i < n; i++)
        s->buf[h(i)] = 0;
}
int inner(struct S *s) { s->in = mki(); s->in->x = 3; return s->in->x; }
/* must not use the old object's facts */
int inner_old(struct S *s)
{
#pragma cereal requires s->in->x == 3
    s->in = mki();
    return 10 / (s->in->x - 2);    /* must be not proved */
}
/* should stay refused */
int alias(struct S *s) { char *o = s->buf; s->buf = mk(8); o[0] = 1; return s->buf[0]; }
int child(struct S *s) { s->nx = (struct S *)mk(8); return s->nx->buf[0]; }
char *val(struct S *s) { char *p = s->buf = mk(8); return p; }
