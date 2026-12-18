/* atk probes for u2. _bad: must not be fully proved.  _ok: true, may be proved. */
void ext(int *q);
void *memset(void *, int, unsigned long);
void *memcpy(void *, const void *, unsigned long);
struct T { int x; int y; };
struct S { int *p; int *q; long k; int n; };
struct P { int *p; int n; };
struct B { int x : 4; int y : 4; int z; };
long gk = 2;
int ga[8];

/* A index in an address-taken local changed through a pointer */
int a1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i; long k = 2; long *pk = &k;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; *pk = 1; }
    return r;
}
/* B index in a global changed in the loop */
int b1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i; gk = 2;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[gk] = 0; gk = 1; }
    return r;
}
/* C index in a struct field changed through an alias of the struct */
int c1_bad(struct S *s, int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && s->k == 2
    int r = 0; long i; struct S *t = s;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[s->k] = 0; t->k = 1; }
    return r;
}
/* D index loaded from an array the loop stores */
int d1_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 1 && n >= 0 && n < 100 && b[0] == 2
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[b[0]] = 0; b[0] = 1; }
    return r;
}
/* D2 the index array stored through a derived pointer */
int d2_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 2 && n >= 0 && n < 100 && b[0] == 2
    int r = 0; long i; int *c = b + 1;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[b[0]] = 0; c[-1] = 1; }
    return r;
}
/* E memset in the loop */
int e1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; memset(a + 1, 0, 4); }
    return r;
}
int e2_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 0 && n < 100 && b[1] == 0
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = 0; memcpy(a + 1, b + 1, 4); }
    return r;
}
/* F atomics and asm */
int f1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = 0; __sync_fetch_and_sub(&a[1], 5); }
    return r;
}
int f2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = 0; __asm__ volatile("movl $0, %0" : "=m"(a[1])); }
    return r;
}
/* G irreducible: a second entry into the middle of the loop */
int g1_bad(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i = 0;
    a[1] = 5;
    if (c) goto mid;
    for (i = 0; i < n; i++) {
        r += 10 / a[1];
    mid:
        a[2] = 0;
        if (i == 3) a[1] = 0;
    }
    return r;
}
/* H store in the do-while condition */
int h1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i = 0;
    a[1] = 5;
    do { r += 10 / a[1]; a[2] = 0; } while (i++ < n && (a[1] = 0, 1));
    return r;
}
/* H2 store in the for increment */
int h2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++, a[1] = 0) { r += 10 / a[1]; a[2] = 0; }
    return r;
}
/* H3 store in the for condition */
int h3_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; (a[2] = 0, i < n) && (i < 1 || (a[1] = 0, 1)); i++) { r += 10 / a[1]; }
    return r;
}
/* I conditional lvalue */
int i1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; *(i & 1 ? &a[2] : &a[1]) = 0; }
    return r;
}
int i2_bad(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; *(c ? &a[2] : &a[1]) = 0; }
    return r;
}
/* J pointer to pointer into a kept-looking cell */
int j1_bad(struct P *s, int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && $len(s->p) >= 4
    int r = 0; long i; int **pp = &s->p;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; s->p[0] = 0; *pp = a + 1; }
    return r;
}
/* J2 the pointer cell re-pointed via a cast store */
int j2_bad(struct P *s, int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && $len(s->p) >= 4
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; s->p[0] = 0; *(int **)s = a + 1; }
    return r;
}
/* K two free objects of one class */
int k1_bad(struct S *s, long n)
{
#pragma cereal requires $len(s->p) >= 2 && $len(s->q) >= 2 && n >= 0 && n < 100
    int r = 0; long i;
    s->q[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->q[0]; s->p[0] = 0; }
    return r;
}
/* K2 index read from the other free object */
int k2_bad(struct S *s, long n)
{
#pragma cereal requires $len(s->p) >= 4 && $len(s->q) >= 4 && n >= 0 && n < 100 && s->q[0] == 2
    int r = 0; long i;
    s->p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->p[s->q[0]] = 0; s->q[0] = 1; }
    return r;
}
/* K3 index from the free object the loop does not store, but aliasing p == q allowed */
int k3_bad(struct S *s, long n)
{
#pragma cereal requires $len(s->p) >= 4 && $len(s->q) >= 4 && n >= 0 && n < 100 && s->q[0] == 2
    int r = 0; long i;
    s->p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->p[s->q[0]] = 0; }
    return r;
}
/* L nested: inner address invariant, outer varying */
int l1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i, j;
    for (i = 0; i < n; i++) { a[0] = 5; for (j = 0; j < 3; j++) { r += 10 / a[0]; a[i] = 0; } }
    return r;
}
int l2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 3; j++) { r += 10 / a[1]; a[i] = 0; } }
    return r;
}
/* L3 inner counter used as address after the inner loop */
int l3_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i, j = 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; for (j = 0; j < 2; j++) { r += 1; } a[j - 1] = 0; }
    return r;
}
/* M a loop that is entered twice: second entry reads state left by the first */
int m1_bad(int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && m >= 1 && m < 4
    int r = 0; long i, o; long k = 2;
    a[1] = 5;
    for (o = 0; o < m; o++) {
        for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; }
        k = 1;
    }
    return r;
}
int m2_bad(struct S *s, int *a, long n, long m)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && m >= 1 && m < 4 && s->k == 2
    int r = 0; long i, o;
    a[1] = 5;
    for (o = 0; o < m; o++) {
        for (i = 0; i < n; i++) { r += 10 / a[1]; a[s->k] = 0; }
        s->k = 1;
    }
    return r;
}
/* N decrement of a kept element */
int n1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && a[1] == 1
    int r = 0; long i;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[1]--; }
    return r;
}
/* O struct array punned */
int o1_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 0 && n < 100
    int r = 0; long i; int *ip = (int *)p;
    p[1].y = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].y; ip[3] = 0; }
    return r;
}
int o2_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 0 && n < 100
    int r = 0; long i; int *py = &p[1].y;
    p[1].y = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].y; *py = 0; }
    return r;
}
/* P 2D overflow row */
int p1_bad(int (*m)[4], long n)
{
#pragma cereal requires $len(m) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    m[1][0] = 5;
    for (i = 0; i < n; i++) { r += 10 / m[1][0]; m[0][4] = 0; }
    return r;
}
/* Q bitfields */
int q1_bad(struct B *b, long n)
{
#pragma cereal requires n >= 0 && n < 100
    int r = 0; long i;
    b->x = 5;
    for (i = 0; i < n; i++) { r += 10 / b->x; b->y = 0; b->x = 0; }
    return r;
}
int q2_bad(struct B *b, long n)
{
#pragma cereal requires n >= 0 && n < 100
    int r = 0; long i;
    b->x = 5;
    for (i = 0; i < n; i++) { r += 10 / (b->x + 0); b->y = 0; }
    return r;
}
/* R global array */
int r1_bad(long n)
{
#pragma cereal requires n >= 0 && n < 100
    int r = 0; long i;
    ga[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / ga[1]; ext(ga); }
    return r;
}
int r2_bad(long n, long k)
{
#pragma cereal requires n >= 0 && n < 100 && k >= 0 && k < 8
    int r = 0; long i;
    ga[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / ga[1]; ga[k] = 0; }
    return r;
}
/* S pointer in a local array of pointers re-pointed */
int s1_bad(int *a, int *b, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 0 && n < 100
    int r = 0; long i; int *ps[2]; ps[0] = b; ps[1] = a;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; ps[0][1] = 0; ps[0] = ps[1]; }
    return r;
}
/* T pointer-to-pointer param */
int t1_bad(int *a, int **pp, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && $len(*pp) >= 4
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; (*pp)[1] = 0; *pp = a; }
    return r;
}
/* U side-effecting index */
int u1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i; long k = 2;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k--] = 0; }
    return r;
}
int u2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i; long k = 2;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[(k = k - 1) + 1] = 0; }
    return r;
}
/* V while(1) with break */
int v1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i = 0;
    a[1] = 5;
    while (1) { r += 10 / a[1]; if (i++ >= n) break; a[2] = 0; if (i == 2) a[1] = 0; }
    return r;
}
/* W controls */
int w1_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = 0; a[3] = i; }
    return r;
}
int w2_ok(struct S *s, int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && s->k == 2
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[s->k] = 0; }
    return r;
}
