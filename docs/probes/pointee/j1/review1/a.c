struct S { char *buf; long n; char *p; };
char *mk(long n);
void use(char *a, char *b);
int use2(char c, char *b);

int clear_after_mk(struct S *s, long n)
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    for (long i = 0; i < n; i++)
        s->buf[i] = 0;
    s->buf = mk(8);
    return 0;
}
int loop_read_then_store(struct S *s, long n)
{
#pragma cereal requires n >= 0 && $len(s->buf) >= 101
    int r = 0;
    for (long i = 0; i < n; i++)
        r += s->buf[100];
    s->buf = mk(8);
    return r;
}
void idx(struct S *s, long i) { s[i].buf = mk(8); }
int idx2(struct S *s, long i)
{
#pragma cereal requires $len(s) > 3
    s[i & 3].buf = mk(8);
    return s->buf[0];
}
int idx3(struct S *s, long i)
{
#pragma cereal requires $len(s) > 3 && $len(s->buf) >= 1
    s[1].p = mk(8);
    s->buf = mk(8);
    return s->buf[0];
}
void sib(struct S *s) { use(s->buf, s->buf = mk(8)); }
int sib2(struct S *s) {
#pragma cereal requires $len(s->buf) >= 1
 return use2(s->buf[0], s->buf = mk(8)); }
char *rea(struct S *s, long n) { s->buf = mk(n); return s->buf; }
