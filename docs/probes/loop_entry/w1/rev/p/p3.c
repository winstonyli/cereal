struct S { int *p; int n; int w[4]; };
struct Q { struct S *s; int k; };
int n1(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50 && m >= 0 && m < 50
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < m; j++) { a[0] = j; } r += 10 / a[1]; }
    return r;
}
int n2(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50 && m >= 0 && m < 50
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < m; j++) { a[0] = j; a[j & 1] = 0; } r += 10 / a[1]; }
    return r;
}
int n3(struct S *s, long n, long m)
{
#pragma cereal requires $len(s) >= 1 && n >= 0 && n < 50 && m >= 0 && m < 50
    int r = 0; long i, j;
    s->w[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < m; j++) { s->w[0] = j; } r += 10 / s->w[1]; }
    return r;
}
int n4(struct Q *q, long n)
{
#pragma cereal requires $len(q) >= 1 && $len(q->s) >= 1 && n >= 0 && n < 50
    int r = 0; long i;
    q->s->w[1] = 5;
    for (i = 0; i < n; i++) { q->s->w[0] = i; r += 10 / q->s->w[1]; }
    return r;
}
int n5(struct S *s, long n)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    s->w[1] = 5;
    for (i = 0; i < n; i++) { s->p[0] = i; r += 10 / s->w[1]; }
    return r;
}
int n6(struct S *s, long n)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    s->p[1] = 5;
    for (i = 0; i < n; i++) { s->p[0] = i; r += 10 / s->p[1]; }
    return r;
}
int n7(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i; int *q;
    a[1] = 5;
    for (i = 0; i < n; i++) { q = a + 1; q[0] = 0; r += 10 / a[1]; }
    return r;
}
int n8(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { b[1] = 0; r += 10 / a[1]; }
    return r;
}
int n9(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50 && k >= 0 && k < 4
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; if (i == 2) k = 1; }
    return r;
}
int n10(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50 && k >= 0 && k < 4
    int r = 0; long i; long kk = k;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[kk] = 0; kk = 1; }
    return r;
}
