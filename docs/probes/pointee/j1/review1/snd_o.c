struct S { char *buf; long n; };
char *mk(long n);

/* O1 indexed fresh store, the field's element-0 path read before it only */
int o1(struct S *s, long i)
{
#pragma cereal requires $len(s) >= 2 && $len(s->buf) >= 101
    int r = s->buf[100];
    s[i].buf = mk(8);
    return r;
}
/* O2 constant nonzero index */
int o2(struct S *s)
{
#pragma cereal requires $len(s) >= 2 && $len(s->buf) >= 101
    int r = s->buf[100];
    s[1].buf = mk(8);
    return r;
}
/* O3 pointer local at an offset */
int o3(struct S *s)
{
#pragma cereal requires $len(s) >= 2 && $len(s->buf) >= 101
    int r = s->buf[100];
    struct S *q = s + 1;
    q->buf = mk(8);
    return r;
}
/* O4 control: element 0 */
int o4(struct S *s)
{
#pragma cereal requires $len(s) >= 2 && $len(s->buf) >= 101
    int r = s->buf[100];
    s[0].buf = mk(8);
    return r;
}
