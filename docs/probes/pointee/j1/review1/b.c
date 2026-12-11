struct S { char *buf; long n; char *p; };
char *mk(long n);
void use(char *a, char *b);
int g(char *p);

int idx4(struct S *s, long i)
{
#pragma cereal requires $len(s) > 3 && $len(s->buf) >= 1
    int r = s->buf[0];
    s[i & 3].buf = mk(8);
    return r;
}
int idx5(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 1
    int r = s->buf[0];
    (s + 1)->buf = mk(8);
    return r;
}
/* interior pointer held in a local */
int interior(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 5
    char *q = s->buf + 1;
    s->buf = mk(8);
    return q[3];
}
/* call arg then store */
int callarg(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 5
    int r = g(s->buf);
    s->buf = mk(8);
    return r;
}
/* ret after store, lazy */
char *lazy(struct S *s) { if (!s->buf) s->buf = mk(8); return s->buf; }
int lazy2(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 1
    if (!s->buf) s->buf = mk(8);
    return s->buf[0];
}
int lazy3(struct S *s)
{
    if (!s->buf) s->buf = mk(8);
    return s->buf[0];
}
/* nullness after store */
int nul(struct S *s)
{
    s->buf = mk(8);
    if (!s->buf) return s->buf[0];
    return 0;
}
int nul2(struct S *s)
{
    s->buf = mk(8);
    if (s->buf) return s->buf[0];
    return 0;
}
