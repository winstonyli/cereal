struct S { char *buf; long n; };
char *mk(long n);

/* L1 control: loop proved from requires and an invariant, no fresh store */
void l1(struct S *s, long n)
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    for (long i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && i <= n
        s->buf[i] = 0;
    }
}
/* L2 same loop, a fresh store after it that nothing reads back */
void l2(struct S *s, long n)
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    for (long i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && i <= n
        s->buf[i] = 0;
    }
    s->buf = mk(8);
}
/* L3 fresh store in an early-return branch before the loop */
void l3(struct S *s, long n, int c)
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    if (c) { s->buf = mk(8); return; }
    for (long i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && i <= n
        s->buf[i] = 0;
    }
}
/* L4 the store is to a different struct's field; the loop is over s->buf */
void l4(struct S *s, struct S *t, long n)
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    t->buf = mk(8);
    for (long i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && i <= n
        s->buf[i] = 0;
    }
}
/* L5 fresh store of the field the loop reads, but after the loop, with the loop's result used */
long l5(struct S *s, long n)
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    long r = 0;
    for (long i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && i <= n
        r += s->buf[i];
    }
    if (!s->buf) s->buf = mk(8);
    return r;
}
