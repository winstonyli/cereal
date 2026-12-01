struct S { int *buf; int n; };
int *mk(void);
/* A: ?: arms, same allocation, different offsets */
int tern_off(int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *p = c ? a + 1 : a + 2;
    return p[0];
}
/* B: ?: arms, different allocations */
int tern_two(int *a, int *b, int c)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 1
    int *p = c ? a : b;
    return p[3];
}
/* C: param in one branch, field-load path in the other */
int param_path(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *p;
    if (c) p = a; else p = s->buf;
    return p[3];
}
/* D: p = q, q reassigned */
int alias_re(int *a, int *b, int c)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4
    int *q = a;
    int *p = q;
    if (c) q = b;
    return p[3] + q[3];
}
/* E: loop-invariant call result, reassigned offset */
int walk_inv(int n)
{
    int *p = mk();
    int s = 0;
    for (int i = 0; i < n; i++) { s += p[0]; p = p + 1; }
    return s;
}
/* F: NULL init then guard inside loop */
int null_loop(int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int *p = 0;
    int s = 0;
    for (int i = 0; i < n; i++) { if (p) s += p[0]; p = a; }
    return s;
}
/* G: the cmp of two NULLed pointers with different offsets */
int null_eq(int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *p = a + 1;
    int *q = a;
    if (c) { p = 0; q = 0; }
    if (p == q) return a[100];
    return 0;
}
/* H: p++ value use */
int post(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = a;
    int x = *p++;
    return x + p[0];
}
