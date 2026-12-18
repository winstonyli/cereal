int vscan(const char *f, ...);
void nscan(const char *f, int *q);
struct S { int a; int b; };
int w1(int *p)
{
#pragma cereal ensures return == 0
    int b = p[0];
    vscan("x", p);
    return p[0] - b;
}
int w1n(int *p)
{
#pragma cereal ensures return == 0
    int b = p[0];
    nscan("x", p);
    return p[0] - b;
}
int w2(void)
{
#pragma cereal ensures return == 0
    int b[2];
    b[0] = 0; b[1] = 0;
    vscan("x", b);
    return b[0];
}
int w2n(void)
{
#pragma cereal ensures return == 0
    int b[2];
    b[0] = 0; b[1] = 0;
    nscan("x", b);
    return b[0];
}
int w3(struct S *s)
{
#pragma cereal ensures return == 0
    int b = s->a;
    vscan("x", &s->a);
    return s->a - b;
}
int w4(struct S *s)
{
#pragma cereal ensures return == 0
    int b = s->a;
    vscan("x", s);
    return s->a - b;
}
int w5(int n, double d, struct S t)
{
    vscan("x", d);
    vscan("x", t);
    return n;
}
int w6(int n)
{
#pragma cereal ensures return == 1
    return vscan("x", n);
}
int w7(int n)
{
#pragma cereal ensures return >= 0
    int r = vscan("x", n);
    return r;
}
int uproto();
int w8(int n)
{
    return uproto(n, 1, 2);
}
