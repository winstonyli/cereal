/* atk4: indices through locals arrays, struct locals, pointer params, derived pointers */
struct S { int *p; int *q; long k; int n; };
struct T { int x; int y; };

/* local array holds the index */
int la1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i; int idx[2];
    idx[0] = 2; idx[1] = 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[idx[0]] = 0; idx[0] = 1; }
    return r;
}
int la2_bad(int *a, long n, long j)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100 && j >= 0 && j < 2
    int r = 0; long i; int idx[2];
    idx[0] = 2; idx[1] = 2;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[idx[0]] = 0; idx[j] = 1; }
    return r;
}
int la3_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i; int idx[2];
    idx[0] = 2; idx[1] = 1;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[idx[0]] = 0; idx[1] = 0; }
    return r;
}
/* local struct holds the index */
int ls1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i; struct T t;
    t.x = 2; t.y = 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[t.x] = 0; t.x = 1; }
    return r;
}
int ls2_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i; struct T t;
    t.x = 2; t.y = 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[t.x] = 0; t.y = 1; }
    return r;
}
/* the index is the pointee of a pointer param, changed in the loop */
int pp1_bad(int *a, int *pk, long n)
{
#pragma cereal requires $len(a) >= 8 && $len(pk) >= 1 && n >= 1 && n < 100
    int r = 0; long i;
    if (*pk != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[*pk] = 0; *pk = 1; }
    return r;
}
int pp2_bad(int *a, int *pk, long n)
{
#pragma cereal requires $len(a) >= 8 && $len(pk) >= 1 && n >= 1 && n < 100
    int r = 0; long i;
    if (*pk != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[*pk] = 0; pk[0] = pk[0] - 1; }
    return r;
}
/* derived pointer into a reads/stores the index cell */
int dp1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i; int *pk = a + 3;
    if (a[3] != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[*pk] = 0; a[3] = 1; }
    return r;
}
int dp2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i; int *pk = a + 3;
    if (a[3] != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[a[3]] = 0; *pk = 1; }
    return r;
}
int dp3_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i; int *pk = a + 3;
    if (a[3] != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[*pk] = 0; *pk = 1; }
    return r;
}
/* the index cell is the same element as the stored one via a different path of the struct */
int sp1_bad(struct S *s, int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && $len(s->p) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    if (s->p[0] != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[s->p[0]] = 0; s->p[0] = 1; }
    return r;
}
/* index from a field the loop stores through the field of a second struct param that may alias? (assumed distinct) */
int sp2_bad(struct S *s, int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && $len(s->p) >= 4 && n >= 1 && n < 100 && s->k == 2
    int r = 0; long i; long m = s->k;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[m] = 0; m = s->k - 1; }
    return r;
}
/* the index changes by an expression of the counter that is invariant on one iteration only (mod) */
int mo1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[(i % 7) == 3] = 0; }
    return r;
}
/* store value used as later index: a[a[2]] with a[2] stored in the loop elsewhere */
int vi1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5; a[2] = 3; a[3] = 7;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[a[2]] = 0; a[2] = 1; }
    return r;
}
/* conditionally stored index cell */
int vi2_bad(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5; a[2] = 3;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[a[2]] = 0; if (c) a[2] = 1; }
    return r;
}
/* a[2] changed in the inner loop only, used as index in the outer loop store */
int vi3_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[1] = 5; a[2] = 3;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[a[2]] = 0; for (j = 0; j < 2; j++) a[2] = 1; }
    return r;
}
/* memory-carried index in an inner region: stored by the outer loop after the inner loop */
int vi4_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[1] = 5; a[2] = 3;
    for (i = 0; i < n; i++) { for (j = 0; j < 2; j++) { r += 10 / a[1]; a[a[2]] = 0; } a[2] = 1; }
    return r;
}
/* swap pair */
int sw1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n < 100
    int r = 0; long i, t; long j = 1, k = 2;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; t = j; j = k; k = t; }
    return r;
}
/* pointer swap */
int sw2_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 8 && $len(b) >= 8 && n >= 1 && n < 100
    int r = 0; long i; int *p = b, *q = a, *t;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; p[1] = 0; t = p; p = q; q = t; }
    return r;
}
