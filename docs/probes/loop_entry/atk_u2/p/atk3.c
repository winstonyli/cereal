/* atk3: untouched arrays, struct arrays, field arrays, misc */
struct S { int *p; int *q; long k; int n; };
struct T { int x; int y; };
struct W { struct T *t; long k; };

/* array untouched before the loop; stored by constant at the read index? */
int ut1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    for (i = 0; i < n; i++) { r += 10 / a[2]; a[2] = 5; }
    return r;
}
int ut2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = 5; }
    return r;
}
/* untouched, guarded read inside the loop */
int ut3_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    for (i = 0; i < n; i++) { if (a[1] != 0) r += 10 / a[1]; a[1] = 0; }
    return r;
}
int ut4_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    for (i = 0; i < n; i++) { if (a[1] != 0) r += 10 / a[1]; a[2] = 0; }
    return r;
}
/* untouched, read after the loop */
int ut5_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    long i;
    for (i = 0; i < n; i++) { a[2] = 0; }
    return 10 / a[2];
}
int ut6_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    long i;
    for (i = 0; i < n; i++) { a[2] = 0; }
    return 10 / a[3];
}
int ut7_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    long i;
    for (i = 0; i < n; i++) { a[2] = 5; }
    return 10 / a[2];
}
int ut8_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    long i;
    for (i = 0; i < n; i++) { a[2] = 5; }
    return 10 / a[2];
}
/* store index unknown param, read at constant, array untouched */
int ut9_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && k >= 0 && k < 4
    long i;
    for (i = 0; i < n; i++) { a[k] = 5; }
    a[1] = 5;
    return 10 / a[k];
}
int ut10_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && k >= 0 && k < 4
    long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { a[k] = 0; }
    return 10 / a[1];
}
/* struct array elements */
int sa1_bad(struct T *p, long n, long k)
{
#pragma cereal requires $len(p) >= 4 && n >= 0 && n < 100 && k >= 0 && k < 4
    int r = 0; long i;
    p[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].x; p[k].x = 0; }
    return r;
}
int sa2_ok(struct T *p, long n, long k)
{
#pragma cereal requires $len(p) >= 4 && n >= 0 && n < 100 && k >= 0 && k < 4
    int r = 0; long i;
    p[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].x; p[k].y = 0; }
    return r;
}
int sa3_bad(struct W *w, long n)
{
#pragma cereal requires $len(w) >= 1 && $len(w->t) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    w->t[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / w->t[1].x; w->t[w->k].x = 0; }
    return r;
}
/* store x of element then read y of element, same offset class? */
int sa4_bad(struct T *p, struct T *q, long n)
{
#pragma cereal requires $len(p) >= 4 && $len(q) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    p[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].x; p[1].x = q[1].x; }
    return r;
}
/* two arrivals via if/else with different store addresses held in the same variable */
int ar2_bad(int *a, long n, int c, long k1)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100 && k1 >= 0 && k1 < 4
    int r = 0; long i, k;
    a[1] = 5;
    if (c) k = k1; else k = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; }
    return r;
}
/* element read in the loop at an index that is stored later in the same iteration, cond */
int rd1_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100 && k >= 0 && k < 4
    int r = 0; long i;
    a[1] = 5; a[k] = 7;
    for (i = 0; i < n; i++) { r += 10 / a[k]; a[1] = 0; }
    return r;
}
/* freed memory of previous region: two sibling loops with different invariant addresses; third read */
int sib1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { a[2] = 0; }
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[1] = a[2]; }
    return r;
}
int sib2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5; a[2] = 5;
    for (i = 0; i < n; i++) { a[3] = 0; }
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[1] = a[3]; }
    return r;
}
int sib3_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5; a[2] = 5;
    for (i = 0; i < n; i++) { a[3] = 0; }
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = a[3]; }
    return r;
}
/* read what the inner loop stores but index uses outer-invariant: nested invariants differ across outer iterations */
int nest1_bad(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100 && m >= 1 && m < 4
    int r = 0; long i, o; long k = 2;
    a[1] = 5;
    for (o = 0; o < m; o++) {
        for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; }
        k = k - 1;
    }
    return r;
}
int nest2_bad(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100 && m >= 1 && m < 4
    int r = 0; long i, o; long k = 2;
    for (o = 0; o < m; o++) {
        a[1] = 5;
        for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; }
        k = k - 1;
    }
    return r;
}
int nest3_bad(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100 && m >= 1 && m < 4
    int r = 0; long i, o; long k = 2;
    for (o = 0; o < m; o++) {
        for (i = 0; i < n; i++) { a[1] = 5; r += 10 / a[1]; a[k] = 0; a[1] = 0; }
        k = 1;
    }
    return r;
}
/* triple nesting */
int nest4_bad(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 10 && m >= 1 && m < 4
    int r = 0; long i, o, j; long k = 2;
    a[1] = 5;
    for (o = 0; o < m; o++) {
        for (j = 0; j < 2; j++) {
            for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; }
            k = 1;
        }
    }
    return r;
}
