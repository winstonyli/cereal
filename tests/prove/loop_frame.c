/* The frame of a field array a loop stores (survey u2, 2026-12-17; docs/PROVE_LOOP_ENTRY_PLAN.md).  A store to one element of an
 * integer array frees only that element when every store the loop makes to the array writes one address the same at every
 * iteration; a store whose address varies, or a call, still frees the whole memory.  _bad: some goal stays not proved (a pointer
 * alias, an index the loop changes, a varying or unknown target, a call, an inner loop, or a path the frame does not describe);
 * _ok: every goal is proved, except f2_ok, whose remaining goals are bounds of a call's result (not proved, never wrongly proved).
 * The output has no refusal of the back-edge check ("a loop changes a cell the loop scan missed").  The two char/short views of an
 * int array of the survey's probes are not here: they are refused before any loop is reached. */
void ext(int *q);
int *mk(void);
struct T { int x; int y; };
struct U { struct T *a; struct T *b; int n; };
struct S { int *p; int n; };

/* 1 pointer into the array: q = a + 1, q[0] is a[1] */
int q1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i; int *q = a + 1;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; q[0] = 0; }
    return r;
}
/* 2 same, the alias is a parameter-sized offset */
int q2_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && k == 1
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; }
    return r;
}
/* 3 store index and read index both parameters, no relation */
int q3_bad(int *a, long n, long j, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && j >= 0 && j < 4 && k >= 0 && k < 4
    int r = 0; long i;
    a[j] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[j]; a[k] = 0; }
    return r;
}
/* 3b the same with j != k known: proved */
int q3_ok(int *a, long n, long j, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100 && j >= 0 && j < 4 && k >= 0 && k < 4 && j != k
    int r = 0; long i;
    a[j] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[j]; a[k] = 0; }
    return r;
}
/* 4 the index equals the read index on one iteration only */
int q4_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i;
    a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[3]; a[i] = 0; }
    return r;
}
/* 5 a conditional store at the read index */
int q5_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[3]; if (i == 7) a[3] = 0; }
    return r;
}
/* 5b conditional store elsewhere: proved */
int q5_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[3]; if (i == 7) a[2] = 0; }
    return r;
}
/* 6 a call in the loop */
int c1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; a[1] = 0; ext(a); }
    return r;
}
/* 7 a call in an inner loop only */
int c2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i, j;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; for (j = 0; j < 2; j++) { a[1] = 0; ext(a); } }
    return r;
}
/* 8 nested: the inner loop stores the read element */
int n1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; for (j = 0; j < 3; j++) a[1] = 0; }
    return r;
}
/* 9 nested: the inner loop stores a varying element, the outer reads a constant one */
int n2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; for (j = 0; j < 3; j++) a[j] = 0; }
    return r;
}
/* 10 nested: the outer index varies, the inner stores it */
int n3_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) for (j = 0; j < 3; j++) a[i] = 0;
    return r + 10 / a[1];
}
/* 11 nested: element stored in the inner loop, read after the inner loop, in the outer */
int n4_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 3; j++) a[1] = 0; r += 10 / a[1]; }
    return r;
}
/* 12 nested ok: the inner stores a[2], the outer reads a[1] after the inner loop */
int n4_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 3; j++) a[2] = 0; r += 10 / a[1]; }
    return r;
}
/* 13 the store index is a scalar that changes in the loop */
int k1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i; long k = 1;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; a[k] = 0; k = 0; }
    return r;
}
/* 14 the store index is changed in an inner loop */
int k2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i, j; long k = 1;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; for (j = 0; j < 2; j++) { a[k] = 0; k = 0; } }
    return r;
}
/* 15 the store index is read from the array the loop stores */
int m1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    a[0] = 5; a[1] = 1;
    for (i = 0; i < n; i++) { a[a[1]] = 0; a[1] = 0; r += 10 / a[0]; }
    return r;
}
/* 16 the store index is read from another array the loop leaves alone, which may hold the read index */
int m2_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 1 && n >= 1 && n < 100
    int r = 0; long i;
    if (b[0] < 0 || b[0] >= 4) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { a[b[0]] = 0; r += 10 / a[1]; }
    return r;
}
/* 17 ... and known to differ: proved */
int m2_ok(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 1 && n >= 1 && n < 100
    int r = 0; long i;
    if (b[0] != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { a[b[0]] = 0; r += 10 / a[1]; }
    return r;
}
/* 18 two arrivals with different indices, one hits */
int a1_bad(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i, k;
    a[0] = 5;
    if (c) k = 0; else k = 1;
    for (i = 0; i < n; i++) { r += 10 / a[0]; a[k] = 0; }
    return r;
}
/* 19 two arrivals, neither hits: proved? */
int a1_ok(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i, k;
    a[0] = 5;
    if (c) k = 2; else k = 1;
    for (i = 0; i < n; i++) { r += 10 / a[0]; a[k] = 0; }
    return r;
}
/* 20 the cell is not re-pointed: s->p[1] is not s->p[0] */
int p1_ok(struct S *s, int *t, long n)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 4 && $len(t) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    s->p[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[0]; s->p[1] = 0; }
    return r;
}
/* 21 the cell is re-pointed to a call result in the loop */
int p2_bad(struct S *s, long n)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    s->p[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[0]; s->p[1] = 0; s->p = mk(); }
    return r;
}
/* 24 struct copy in the loop */
int s1_bad(struct T *p, struct T *q, long n)
{
#pragma cereal requires $len(p) >= 1 && $len(q) >= 1 && n >= 1 && n < 100
    int r = 0; long i;
    p->x = 5; q->x = 0; q->y = 0;
    for (i = 0; i < n; i++) { r += 10 / p->x; *p = *q; }
    return r;
}
/* 25 memcpy-like element loop */
int mc_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 100 && $len(b) >= 100 && n >= 1 && n < 100
    int r = 0; long i;
    a[0] = 5; b[0] = 0;
    for (i = 0; i < n; i++) { a[i] = b[i]; }
    return r + 10 / a[0];
}
/* 26 free object from a call may overlap a parameter */
int f1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i; int *p = mk();
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; p[0] = 0; }
    return r;
}
/* 27 free object, two elements of it */
int f2_ok(long n)
{
#pragma cereal requires n >= 1 && n < 100
    int r = 0; long i; int *p = mk();
    if (!p) return 0;
    p[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / p[0]; p[1] = 0; }
    return r;
}
/* 28 free object: same element */
int f2_bad(long n)
{
#pragma cereal requires n >= 1 && n < 100
    int r = 0; long i; int *p = mk();
    if (!p) return 0;
    p[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / p[0]; p[0] = 0; }
    return r;
}
/* 29 store-then-break */
int b1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { if (i == 3) { a[1] = 0; break; } }
    return r + 10 / a[1];
}
/* 30 the store comes after the read in the body, a back edge after: iteration 2 sees zero */
int b2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2 && n < 100
    int r = 0; long i;
    a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[1] = a[1] - 5; }
    return r;
}
/* 31 goto loop */
int g1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    long i = 0; int r = 0;
    a[1] = 5;
top:
    if (i >= n) return r;
    r += 10 / a[1];
    a[1] = 0;
    i++;
    goto top;
}
/* 32 goto loop, element elsewhere: proved */
int g1_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    long i = 0; int r = 0;
    a[1] = 5;
top:
    if (i >= n) return r;
    r += 10 / a[1];
    a[2] = 0;
    i++;
    goto top;
}
/* 33 a field array of a struct parameter pointer: x apart from y */
int f3_ok(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 1 && n >= 1 && n < 100
    int r = 0; long i;
    p->x = 5;
    for (i = 0; i < n; i++) { r += 10 / p->x; p->y = 0; }
    return r;
}
/* 34 array of structs: p[1].x vs p[0].x */
int f4_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    p[0].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[0].x; p[i].x = 0; }
    return r;
}
/* 35 array of structs: the stored element is p[1], the read p[0]: proved */
int f4_ok(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 1 && n < 100
    int r = 0; long i;
    p[0].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[0].x; p[1].x = 0; }
    return r;
}
/* 36 the loop's stored address uses a register-held temporary (a post-increment index) */
int t1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 100 && n >= 1 && n < 50
    int r = 0; long i; long k = 0;
    a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[3]; a[k++] = 0; }
    return r;
}
/* 37 index computed from a loop-fresh scalar combined with a constant */
int t2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 100 && n >= 5 && n < 50
    int r = 0; long i;
    a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[3]; a[i * 3 - 6] = 0; }
    return r;
}
/* 38 unsigned wrap of the index */
int t3_bad(int *a, unsigned long n)
{
#pragma cereal requires $len(a) >= 100 && n >= 1 && n < 50
    int r = 0; unsigned long i;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; a[i - i] = 0; }
    return r;
}
/* 40 field of an object reached through a cell: the stored object may be the read one */
int u1_bad(struct U *u, long n)
{
#pragma cereal requires $len(u) >= 1 && $len(u->a) >= 1 && $len(u->b) >= 1 && n >= 0 && n < 30
    int r = 0; long i;
    u->a->x = 5;
    for (i = 0; i < n; i++) { u->b->x = 0; r += 10 / u->a->x; }
    return r;
}

/* 41 a pointer cell re-pointed to another array in the loop; t[0] is 0 */
int p3_bad(struct S *s, int *t, long n)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 4 && $len(t) >= 4 && n >= 2 && n < 100
    int r = 0; long i;
    s->p[0] = 5; t[0] = 0;
    for (i = 0; i < n; i++) { r += 10 / s->p[0]; s->p[1] = 0; s->p = t; }
    return r;
}
/* 42 one invariant store and one varying store to the array */
int s2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i;
    a[3] = 5;
    for (i = 0; i < n; i++) { a[2] = 0; a[i + 3] = 1; }
    return r + 10 / a[3];
}
/* 43 a moving pointer stores */
int q6_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i; int *q = a;
    a[0] = 5;
    for (i = 0; i < n; i++) { *q = 0; q++; }
    return r + 10 / a[0];
}
/* 44 inner loop stores the outer index, outer reads element 0 */
int n5_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[0] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 2; j++) a[i] = 0; r += 10 / a[0]; }
    return r;
}
/* 45 two loops: the first stores the element the second reads */
int l1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) a[1] = 0;
    for (j = 0; j < n; j++) r += 10 / a[1];
    return r;
}
/* 46 two loops: the first stores another element */
int l1_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) a[2] = 0;
    for (j = 0; j < n; j++) r += 10 / a[1];
    return r;
}
/* 47 the store index is a kept pointer-offset local that a sibling loop moved before */
int l2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i, j; long k = 0;
    a[0] = 5;
    for (i = 0; i < n; i++) k++;
    for (j = 0; j < n; j++) { r += 10 / a[0]; a[k - n] = 0; }
    return r;
}
/* 48 an initializer list whose elements store the same element, unsequenced: seq_pois gives the memory a fresh value, which no frame
 * describes, so the loop frees the whole array (this was refused as "a loop changes a cell the loop scan missed") */
int x1_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    long i;
    for (i = 0; i < n; i++) { int w[2] = { a[1] = 3, a[1] = 4 }; a[2] = w[0]; }
    return 0;
}
