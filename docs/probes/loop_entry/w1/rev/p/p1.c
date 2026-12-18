struct R { int v[4]; };
void *memcpy(void *, const void *, unsigned long);
void *memset(void *, int, unsigned long);
int bi_memcpy_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; __builtin_memcpy(a, b, 8); }
    return r;
}
int bi_memset_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; __builtin_memset(a, 0, 8); }
    return r;
}
int lib_memset_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; memset(a, 0, 8); }
    return r;
}
int scopy_bad(struct R *p, struct R *q, long n)
{
#pragma cereal requires $len(p) >= 1 && $len(q) >= 1 && n >= 0 && n < 50
    int r = 0; long i;
    p->v[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / p->v[1]; *p = *q; }
    return r;
}
int scopy2_bad(struct R *p, struct R *q, long n)
{
#pragma cereal requires $len(p) >= 1 && $len(q) >= 1 && n >= 0 && n < 50
    int r = 0; long i; struct R t;
    p->v[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / p->v[1]; p->v[0] = 1; t = *q; *p = t; }
    return r;
}
int cmpd_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[1] -= 5; }
    return r;
}
int post_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    a[1] = 1;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[1]--; }
    return r;
}
int inner_bad(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50 && m >= 0 && m < 50
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < m; j++) a[1] = 0; r += 10 / a[1]; }
    return r;
}
int inner2_bad(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50 && m >= 0 && m < 50
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[0] = 1; for (j = 0; j < m; j++) a[1] = a[1] - 5; }
    return r;
}
int brk_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { if (i == 3) { a[1] = 0; break; } }
    return 10 / a[1];
}
int cont_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; if (i == 3) { a[1] = 0; continue; } }
    return r;
}
int dw_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 50
    int r = 0; long i = 0;
    a[1] = 5;
    do { r += 10 / a[1]; a[1] = 0; i++; } while (i < n);
    return r;
}
int loc_bad(long n)
{
#pragma cereal requires n >= 0 && n < 50
    int r = 0; long i;
    for (i = 0; i < n; i++) { int t[2]; t[1] = 5; r += 10 / t[1]; t[1] = 0; }
    return r;
}
int loc2_bad(long n)
{
#pragma cereal requires n >= 0 && n < 50
    int r = 0; long i; int t[2]; t[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / t[1]; t[1] = 0; }
    return r;
}
int sw_bad(int *a, long n, int k)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; switch (k) { case 1: a[1] = 0; break; default: a[2] = 0; } }
    return r;
}
