struct S { char *buf; long n; int *ip; };
char *mk(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) >= n
    ;
}
void *alloc(long n)
{
#pragma cereal ensures $len(return) >= n
    ;
}
char *mk0(long n);
int local(void) { char *q = mk(8); return q[7]; }
int direct(struct S *s) { s->buf = mk(8); return s->buf[7]; }
int over(struct S *s) { s->buf = mk(8); return s->buf[8]; }
int nocontract(struct S *s) { s->buf = mk0(8); return s->buf[0]; }
int viavoid(struct S *s) { s->ip = alloc(8 * sizeof(int)); return s->ip[7]; }
int viavoid_over(struct S *s) { s->ip = alloc(8 * sizeof(int)); return s->ip[8]; }
int lazy(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 8
    if (!s->n) s->buf = mk(8);
    return s->buf[7];
}
int grow(struct S *s, long i)
{
#pragma cereal requires i >= 0 && i < 100
    s->buf = mk(i + 1);
    return s->buf[i];
}
int loopfill(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 1000
    s->buf = mk(n);
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        s->buf[i] = 0;
    }
    return 0;
}
int inloop(struct S *s, long n)
{
    int r = 0;
    for (long i = 1; i < n; i++) { s->buf = mk(i); r += s->buf[i - 1]; }
    return r;
}
int two(struct S *s) { s->buf = mk(8); s->buf = mk(2); return s->buf[7]; }
