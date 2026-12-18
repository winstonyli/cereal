/* atk2: second probe batch, restricted to what the front end supports. */
void ext(int *q);
struct S { int *p; int *q; long k; int n; };
struct R { int *p; long k; };
struct T { int x; int y; };

/* body-local index declared in the loop from the counter */
int bl1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { long k = i; r += 10 / a[1]; a[k] = 0; }
    return r;
}
/* body-local index, constant on the first iteration only */
int bl2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { long k = (i == 0) ? 2 : 1; r += 10 / a[1]; a[k] = 0; }
    return r;
}
/* body-local pointer */
int bl3_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { int *q = a + i; r += 10 / a[1]; q[0] = 0; }
    return r;
}
/* body-local declared before the loop-carried value is set: uninitialised carry */
int bl4_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { long k; if (i == 0) k = 2; else k = 1; r += 10 / a[1]; a[k] = 0; }
    return r;
}
/* for-init declared inner counter used as the store index in the outer loop's body, inner loop invariant */
int bl5_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { for (long j = i; j < i + 1; j++) { r += 10 / a[1]; a[j] = 0; } }
    return r;
}
/* parameter pointer advanced in the loop */
int pa1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; a[1] = 0; a++; }
    return r;
}
int pa2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i; int *q = a;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; *q = 0; q = q + 1; }
    return r;
}
int pa3_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i; int *q = a;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; *q = 0; q = (i == 0) ? a + 1 : a; }
    return r;
}
/* the base pointer is a struct field the loop advances */
int pa4_bad(struct R *s, int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && $len(s->p) >= 200 && n >= 0 && n < 100
    int r = 0; long i;
    s->p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->p[0] = 0; s->p = s->p + 1; }
    return r;
}
/* the index is a struct field the loop changes in a branch */
int sf1_bad(struct R *s, int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100 && s->k == 2
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[s->k] = 0; if (i == 3) s->k = 1; }
    return r;
}
/* index changed in an inner loop, store in the outer body */
int sf2_bad(struct R *s, int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100 && s->k == 2
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[s->k] = 0; for (j = 0; j < 2; j++) s->k = 1; }
    return r;
}
/* index from an array through a runtime guard, then changed in the loop */
int d1_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 1 && n >= 0 && n < 100
    int r = 0; long i;
    if (b[0] != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[b[0]] = 0; b[0] = 1; }
    return r;
}
int d2_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 2 && n >= 0 && n < 100
    int r = 0; long i; int *c = b + 1;
    if (b[0] != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[b[0]] = 0; c[-1] = 1; }
    return r;
}
int d3_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 2 && n >= 0 && n < 100
    int r = 0; long i;
    if (b[0] != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[b[0]] = 0; if (i == 2) b[0] = 1; }
    return r;
}
/* the other free object of the class supplies the index and is stored */
int k2_bad(struct S *s, long n)
{
#pragma cereal requires $len(s->p) >= 4 && $len(s->q) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    if (s->q[0] != 2) return 0;
    s->p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->p[s->q[0]] = 0; s->q[0] = 1; }
    return r;
}
/* the index object is only read: p and q may alias */
int k3_bad(struct S *s, long n)
{
#pragma cereal requires $len(s->p) >= 4 && $len(s->q) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    if (s->q[0] != 1) return 0;
    s->p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->p[s->q[0]] = 0; }
    return r;
}
int k4_bad(struct S *s, long n)
{
#pragma cereal requires $len(s->p) >= 4 && $len(s->q) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    s->p[1] = 5; s->q[1] = 3;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->q[1] = 0; }
    return r;
}
/* same with an element index parameter on each */
int k5_bad(struct S *s, long n, long j, long m)
{
#pragma cereal requires $len(s->p) >= 4 && $len(s->q) >= 4 && n >= 0 && n < 100 && j >= 0 && j < 4 && m >= 0 && m < 4
    int r = 0; long i;
    s->p[j] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[j]; s->q[m] = 0; }
    return r;
}
/* a call result object stored via invariant index, read through a param pointer of the same class */
int mkint(void);
/* sibling loops: the first moves the index, the second stores it */
int sb1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i, k = 0;
    a[1] = 5;
    for (i = 0; i < n; i++) k = 2 - (i == 1);
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; k = 1; }
    return r;
}
/* the index moves after the store in the same loop only on a path */
int sb2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i, k = 2;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; if (r > 12) k--; }
    return r;
}
/* the index depends on a scalar parameter changed in the loop */
int sp1_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100 && k == 2
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; k -= 1; }
    return r;
}
/* unsigned view of the same ints */
int uv1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i; unsigned *u = (unsigned *)a;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; u[1] = 0; }
    return r;
}
int uv2_bad(unsigned *u, int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(u) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; u[1] = 0; }
    return r;
}
/* a pointer with an offset equal to the read element, taken through an invariant index */
int of1_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100 && k >= 0 && k < 4
    int r = 0; long i; int *q = a + k;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; q[0] = 0; }
    return r;
}
int of2_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100 && k >= -1 && k < 4
    int r = 0; long i; int *q = a + 2;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; q[k] = 0; }
    return r;
}
/* wrap: index overflows to the read element */
int wr1_bad(int *a, long n, unsigned k)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k + 1u] = 0; }
    return r;
}
/* store value depends on the read: invariant address but value feeds back (control) */
int fb1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5; a[2] = 1;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[1] = a[2] - 1; }
    return r;
}
/* the stored cell is read in the loop condition */
int cd1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5; a[2] = 1;
    for (i = 0; i < n && 10 / a[1] > 0; i++) { a[1] = 0; }
    return r;
}
/* loop with early return after store */
int er1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { a[2] = 0; if (i == 1) { a[1] = 0; } r += 10 / a[1]; }
    return r;
}
/* two arrivals: one sets the index so that the store hits */
int ar1_bad(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i, k;
    a[1] = 5;
    if (c) k = 1; else k = 2;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; }
    return r;
}
/* the loop is entered inside an outer loop, the index being outer-varying */
int ou1_bad(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100 && m >= 1 && m < 5
    int r = 0; long i, o;
    for (o = 0; o < m; o++) { a[1] = 5; for (i = 0; i < n; i++) { r += 10 / a[1]; a[o] = 0; } }
    return r;
}
int ou2_bad(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100 && m >= 1 && m < 5
    int r = 0; long i, o;
    for (o = 0; o < m; o++) { a[o + 1] = 5; for (i = 0; i < n; i++) { r += 10 / a[o + 1]; a[o + 1 - 1 + (i > 3)] = 0; } }
    return r;
}
/* the inner loop's store is invariant, the outer loop reads what the inner stored in the previous outer iteration */
int ou3_bad(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100 && m >= 1 && m < 5
    int r = 0; long i, o;
    a[0] = 5; a[1] = 5;
    for (o = 0; o < m; o++) { r += 10 / a[1]; for (i = 0; i < n; i++) { a[o] = 0; } }
    return r;
}
/* do-while and while forms */
int dw1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i = 0; long k = 2;
    a[1] = 5;
    do { r += 10 / a[1]; a[k] = 0; k = 1; } while (++i < n);
    return r;
}
/* the control: truly invariant, distinct */
int ok1_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100 && k == 3
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; }
    return r;
}
