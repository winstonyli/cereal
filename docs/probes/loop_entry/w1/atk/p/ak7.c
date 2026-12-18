struct T { int x; int y; };
struct S { int *p; int n; long k; };
/* true programs: precision cost of the guard */
int o01_ok(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100
    int r = 0; long i, k; a[1] = 5; if (c) k = 2; else k = 3;
    for (i = 0; i < n; i++) { r += 10 / a[1]; if (i & 1) continue; a[k] = 0; }
    return r;
}
int o02_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 8
    int r = 0; long i; int *q = a + k; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; if (i & 1) a[k] = 0; else q[0] = 1; }
    return r;
}
int o03_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; a[k + 1] = 2; if (i == 3) break; }
    return r;
}
int o04_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i, j; a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 3; j++) { r += 10 / a[1]; a[k] = j; } }
    return r;
}
int o05_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i, j; a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 3; j++) { a[k] = j; } a[k + 1] = 0; r += 10 / a[1]; }
    return r;
}
int o06_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i = 0; a[1] = 5;
    do { r += 10 / a[1]; a[k] = i; i++; } while (i < n);
    return r;
}
int o07_ok(struct S *s, long n)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 8 && n >= 0 && n < 100 && s->k >= 2 && s->k < 7
    int r = 0; long i; s->p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->p[s->k] = 0; s->p[s->k + 1] = i; }
    return r;
}
int o08_ok(struct T *t, long n, long k)
{
#pragma cereal requires $len(t) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i; t[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / t[1].x; t[k].x = 0; t[k - 1].x = 1; }
    return r;
}
int o09_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; if (i > 5) { a[k] = 0; continue; } a[k] = 1; }
    return r;
}
int o10_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = a[k] + 1; a[k] += 2; a[k]++; }
    return r;
}
int o11_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i, m = k; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[m] = 0; if (i == 4) return r; }
    return r;
}
int o13_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i; a[1] = 5; int *q = a + 2;
    for (i = 0; i < n; i++) { r += 10 / a[1]; q[k - 2] = 0; }
    return r;
}
int o14_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; if (i == 2) { a[k] = 1; goto done; } a[k] = 0; }
done:
    return r;
}
int o15_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 100 && k >= 2 && k < 7
    int r = 0; long i = 0; a[1] = 5;
    while (1) { if (i >= n) break; r += 10 / a[1]; a[k] = 0; i++; }
    return r;
}
